#!/usr/bin/env python3
"""Checks a BeaconBox release folder against the rules of the Publishing Studio.

    python check_release.py <release folder>

Checks store/ (images, screenshots, trailers) and progression.json. Needs
Pillow (pip install pillow); ffprobe, if it is installed, also checks the
trailers' length. Exits with 1 when something must be fixed.
"""
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

try:
    from PIL import Image
except ImportError:
    sys.exit("Pillow is missing: pip install pillow")

MAX_IMAGE_BYTES = 20 * 1024 * 1024
MAX_PIXELS = 100_000_000
MAX_VIDEO_BYTES = 4 * 1024 * 1024 * 1024
MAX_TRAILER_SECONDS = 10 * 60
RATIO_TOLERANCE = 0.01
IMAGE_FORMATS = {"PNG", "JPEG", "WEBP"}
VIDEO_SUFFIXES = {".mp4", ".mov", ".webm"}

# file stem: (Studio slot, minimum width, minimum height, ratio or None)
ART = {
    "capsule": ("Capsule", 460, 215, None),
    "cover": ("Cover 2:3", 600, 900, (2, 3)),
    "widecover": ("Cover 16:9", 1920, 1080, (16, 9)),
    "hero": ("Hero", 1920, 620, None),
    "logo": ("Logo", 1, 1, None),
}
SCREENSHOT = ("Screenshot", 1280, 720, (16, 9))
MIN_SCREENSHOTS, MAX_SCREENSHOTS, MAX_TRAILERS = 4, 20, 5

API_NAME = re.compile(r"^[A-Za-z0-9_.-]{1,64}$")
LIMITS = {"achievements": 500, "stats": 200, "leaderboards": 100}
WRITERS = {"client", "server"}
CHOICES = {
    "kind": {"int", "float"},
    "aggregation": {"set", "increment", "max", "min"},
    "order": {"ascending", "descending"},
    "format": {"number", "milliseconds", "seconds"},
    "rule": {"keepBest", "overwrite"},
}

problems: list[str] = []
notes: list[str] = []


def find(folder: Path, stem: str) -> list[Path]:
    return sorted(path for path in folder.glob(f"{stem}.*") if path.is_file())


def check_image(path: Path, slot: str, min_width: int, min_height: int, ratio) -> None:
    if path.stat().st_size > MAX_IMAGE_BYTES:
        problems.append(f"{path.name}: larger than 20 MB")
    try:
        with Image.open(path) as image:
            kind, (width, height), mode = image.format, image.size, image.mode
            transparent = mode in ("RGBA", "LA", "PA") or "transparency" in image.info
            alpha_used = transparent and image.convert("RGBA").getextrema()[3][0] < 255
    except Exception as error:  # noqa: BLE001 - any unreadable file is a problem
        problems.append(f"{path.name}: cannot be read as an image ({error})")
        return
    if kind not in IMAGE_FORMATS:
        problems.append(f"{path.name}: {kind} is not PNG, JPEG or WebP")
    if width * height > MAX_PIXELS:
        problems.append(f"{path.name}: more than 100 megapixels")
    if width < min_width or height < min_height:
        problems.append(f"{path.name} ({slot}): {width}x{height}, the minimum is {min_width}x{min_height}")
    if ratio:
        expected = ratio[0] / ratio[1]
        if abs(width / height - expected) > expected * RATIO_TOLERANCE:
            problems.append(f"{path.name} ({slot}): {width}x{height} is not {ratio[0]}:{ratio[1]}")
    if slot == "Logo":
        if kind != "PNG":
            problems.append(f"{path.name}: the logo must be a PNG")
        elif not alpha_used:
            problems.append(f"{path.name}: the logo has no transparent pixels")
    notes.append(f"{path.name}: {width}x{height} {kind}")


def check_trailer(path: Path) -> None:
    if path.suffix.lower() not in VIDEO_SUFFIXES:
        problems.append(f"{path.name}: a trailer must be MP4, MOV or WebM")
    if path.stat().st_size > MAX_VIDEO_BYTES:
        problems.append(f"{path.name}: larger than 4 GB")
    if not shutil.which("ffprobe"):
        notes.append(f"{path.name}: length not checked (ffprobe is not installed)")
        return
    result = subprocess.run(
        ["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", str(path)],
        capture_output=True, text=True, check=False,
    )
    try:
        seconds = float(result.stdout.strip())
    except ValueError:
        problems.append(f"{path.name}: ffprobe cannot read it")
        return
    if seconds > MAX_TRAILER_SECONDS:
        problems.append(f"{path.name}: {seconds:.0f} s, at most 10 minutes")
    notes.append(f"{path.name}: {seconds:.0f} s")


def check_store(store: Path) -> None:
    if not store.is_dir():
        problems.append("store/ is missing")
        return
    for stem, (slot, width, height, ratio) in ART.items():
        files = find(store, stem)
        if not files:
            problems.append(f"store/{stem}.png ({slot}) is missing")
        for path in files:
            check_image(path, slot, width, height, ratio)
    screenshots = sorted(path for path in store.glob("screenshot-*") if path.is_file())
    if not MIN_SCREENSHOTS <= len(screenshots) <= MAX_SCREENSHOTS:
        problems.append(f"{len(screenshots)} screenshots: BeaconBox needs 4 to 20")
    for path in screenshots:
        check_image(path, *SCREENSHOT)
    trailers = sorted(path for path in store.glob("trailer*") if path.suffix.lower() in VIDEO_SUFFIXES)
    if not trailers:
        notes.append("no trailer: allowed, but one is recommended")
    if len(trailers) > MAX_TRAILERS:
        problems.append(f"{len(trailers)} trailers: at most 5")
    for path in trailers:
        check_trailer(path)


def check_progression(path: Path) -> None:
    if not path.is_file():
        notes.append("no progression.json: the game has no achievements, stats or leaderboards")
        return
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as error:
        problems.append(f"progression.json: not valid JSON ({error})")
        return
    stats = {}
    for kind, limit in LIMITS.items():
        items = data.get(kind, [])
        if len(items) > limit:
            problems.append(f"progression.json: more than {limit} {kind}")
        seen = set()
        for item in items:
            name = item.get("apiName", "")
            where = f"progression.json, {kind} `{name}`"
            if not API_NAME.match(name):
                problems.append(f"{where}: apiName needs 1 to 64 letters, digits, _, - or .")
            if name in seen:
                problems.append(f"{where}: apiName used twice")
            seen.add(name)
            if not 0 < len(item.get("name", "")) <= 64:
                problems.append(f"{where}: name needs 1 to 64 characters")
            if item.get("writer") not in WRITERS:
                problems.append(f"{where}: writer must be client or server")
            for key, allowed in CHOICES.items():
                if key in item and item[key] not in allowed:
                    problems.append(f"{where}: {key} must be one of {', '.join(sorted(allowed))}")
            if kind == "stats":
                for key in ("kind", "aggregation"):
                    if key not in item:
                        problems.append(f"{where}: {key} is missing")
                stats[name] = item
            if kind == "leaderboards":
                for key in ("order", "format", "rule"):
                    if key not in item:
                        problems.append(f"{where}: {key} is missing")
    for item in data.get("achievements", []):
        where = f"progression.json, achievement `{item.get('apiName', '')}`"
        if len(item.get("description", "")) > 256:
            problems.append(f"{where}: description longer than 256 characters")
        goal = item.get("goal")
        if goal is None:
            continue
        stat = stats.get(goal.get("stat"))
        threshold = goal.get("threshold", 0)
        if stat is None:
            problems.append(f"{where}: its goal names no stat of this file")
            continue
        if not isinstance(threshold, (int, float)) or threshold <= 0:
            problems.append(f"{where}: the goal's threshold must be above 0")
        elif stat.get("kind") == "int" and threshold != int(threshold):
            problems.append(f"{where}: the goal's threshold must be whole for an int stat")
        if item.get("writer") == "server" and stat.get("writer") == "client":
            problems.append(f"{where}: a server achievement can't have a goal on a client stat")
    unknown = set(data) - set(LIMITS)
    if unknown:
        problems.append(f"progression.json: unknown keys {', '.join(sorted(unknown))}")


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    folder = Path(sys.argv[1])
    if not folder.is_dir():
        print(f"no folder {folder}")
        return 2
    check_store(folder / "store")
    check_progression(folder / "progression.json")
    if not any((folder / "build").glob("*/*")):
        problems.append("build/<platform>/ is empty or missing")
    for note in notes:
        print(f"  {note}")
    if problems:
        print(f"\n{len(problems)} to fix:")
        for problem in problems:
            print(f"- {problem}")
        return 1
    print("\nAll checks passed. Look at every image yourself before handing it over.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
