---
name: beaconbox-publishing
description: Makes everything a game needs to be published on BeaconBox - the store page texts, the cover, wide cover, hero, logo and capsule images, screenshots, a trailer, the progression file with achievements, stats and leaderboards, the build and launch settings, cloud save and multiplayer settings, the dedicated server's hosting guide - checks it against BeaconBox's rules and writes a guide for the developer's steps in the Publishing Studio. Use when the user wants to publish, release or submit a game on BeaconBox, or asks for its store page, store art, screenshots, trailer or progression.json. Works for any engine; the beaconbox-godot and beaconbox-unreal skills add the SDK first.
---

# The material for publishing on BeaconBox

You prepare a **release folder** that holds everything the developer enters in the **Publishing Studio** of the BeaconBox client, and a `README.md` that walks them through it. You don't publish: the developer signs in, uploads and submits. Every rule below is checked by BeaconBox; `scripts/check_release.py` in this skill checks the files before you hand them over.

For how BeaconBox itself works (tickets, `net_version`, joining, cloud saves, progression rules), read `docs/README.md` of the BeaconBox SDK (`https://github.com/remne/beaconbox-sdk`).

## 1. The release folder

Make it outside the game's source tree, for example `release/<slug>-<version>/`:

```
README.md              the developer's steps, field by field (section 9)
store-page.md          every text of the store page (section 3)
store/                 capsule.png, cover.png, widecover.png, hero.png, logo.png,
                       screenshot-1.png … screenshot-N.png, trailer.mp4 (section 4)
progression.json       achievements, stats, leaderboards (section 5)
build/windows-x64/     the packaged game, the folder to upload (section 6)
server/                the dedicated server and its Docker files, if there is one
dedicated-server.md    the texts of the Dedicated server section, if there is one (section 8)
```

## 2. What you need from the developer

Take what you can from the project (its name, its README, the code, the build). Ask, in one short list, only for what is missing:

- The **title**, the **developer** and **publisher** names, and the **release date** (or *Coming soon*).
- What players do and what makes the game good, if the project doesn't say.
- Whether you may use generated images (section 4). Never assume yes.
- The **content descriptors** that apply (section 3). They are the developer's own declaration.

## 3. The store page (`store-page.md`)

Write the fields as a table the developer can copy, and the long description between two lines. Limits:

| Field | Rule |
|---|---|
| Title | at most 128 characters |
| Slug | lower-case letters and digits, words joined by single `-`, at most 64 characters. The Studio suggests it from the title. It is the install folder name and can't change after the first approval |
| Short description | at most **300** characters. One or two sentences: what the player does, and for how many players |
| Long description | Markdown, at most 20,000 characters |
| Genres and tags | from BeaconBox's list below, **at least one genre**, at most 20 in all, the most fitting first |
| Developer, publisher | at most 128 characters each |
| Release date | `YYYY-MM-DD`, or *Coming soon* |
| Supported languages | the languages of the game's interface, comma-separated |
| Links | at most 10: a label and an `https://` address |
| System requirements | per operating system, minimum and recommended: OS, processor, memory, graphics, storage; at most 200 characters each |
| Content descriptors | any of: violence, gore, sexual content, strong language, gambling, user-generated content |

**Genres:** Action, Adventure, RPG, Strategy, Simulation, Puzzle, Platformer, Shooter, Racing, Sports, Fighting, Roguelike, Survival, Horror, Sandbox, Visual Novel, Rhythm, Tower Defense.
**Tags:** Indie, Singleplayer, Multiplayer, Co-op, PvP, Open World, Pixel Art, Story Rich, Atmospheric, Sci-fi, Fantasy, Relaxing, Difficult, Local Multiplayer.
The operators of an instance can change this list; the Studio shows the one in effect.

**The long description:** start with `## <Title>` and a short paragraph that says what the game is. Then `### Features` with a list of what really is in the game (modes, maps, number of players, cloud saves, achievements, controller support). Plain and concrete; no claims the game doesn't keep, no keyword lists, no prices, no links to other stores.

**System requirements:** measure them where you can (the build's size on disk for storage, the engine's own minimum for graphics: for example OpenGL 3.3 for Godot's Compatibility renderer, DirectX 12 with Shader Model 6 for Unreal 5). Don't invent recommended values; leave them empty if nobody knows.

## 4. The images and the trailer (`store/`)

| File | Studio slot | Rule |
|---|---|---|
| `capsule.png` | Capsule · store card | at least 460×215 (make 920×430). Art and the title, readable small |
| `cover.png` | Cover 2:3 | **2:3**, at least 600×900 (make 1200×1800). Portrait art with the title |
| `widecover.png` | Cover 16:9 · with the title | **16:9**, at least 1920×1080. Must show the game's title; it is the first picture of *Featured* |
| `hero.png` | Hero · 1920×620 | at least 1920×620 (make 1920×620 or 3840×1240). A wide banner **without** text: BeaconBox lays the title and the buttons over its lower left and darkens that side, so keep the subject in the middle or on the right |
| `logo.png` | Logo · transparent PNG | **PNG with transparency**, the title as a logo, trimmed to its edges, about 800 px wide or more |
| `screenshot-1.png` … | Carousel | **4 to 20**, **16:9**, at least 1280×720 (make 1920×1080). Real gameplay, no menus only |
| `trailer.mp4` | Carousel | optional but recommended, up to 5. MP4 (H.264 and AAC), MOV or WebM, at most 10 minutes and 4 GB |

All images: PNG, JPEG or WebP (the logo PNG only), at most 20 MB and 100 megapixels each. "2:3" and "16:9" allow 1% difference. Captions: at most 200 characters.

**How to make them:**

- **Screenshots and the trailer come from the running game.** Never draw, generate or retouch a screenshot so that it shows something the game doesn't.
  - Godot: run the game at 1920×1080 and save the frame with `get_viewport().get_texture().get_image().save_png(path)` from a small debug script or key, or record with Movie Maker mode (`--write-movie frames/shot.png --fixed-fps 60`, or `.avi`).
  - Unreal: the console command `HighResShot 1920x1080`, or a Level Sequence rendered with the Movie Render Queue for the trailer.
  - Pick moments that show the game at its best and different places, modes and the number of players. Hide debug text and the mouse cursor.
- **The trailer:** 30 to 90 seconds of gameplay, cut with `ffmpeg`: a title card, the best moments, the title and *On BeaconBox* at the end. `ffmpeg -i in -c:v libx264 -pix_fmt yuv420p -crf 18 -c:a aac -b:a 192k -movflags +faststart trailer.mp4`. Music and sounds only from the game or with a license that allows it.
- **The art (capsule, covers, hero, logo):** compose it from renders of the game itself, a still from a good camera angle, scaled and cropped to the exact size (Pillow or ImageMagick), with the title from the logo. The game's own fonts, or fonts whose license allows it.
- **Generated images** (by an image model) only if the developer said yes, and only for the art, never for screenshots. They must show the game's real look and characters.
- Never use other games' or brands' characters, logos or screenshots.

## 5. The progression file (`progression.json`)

The developer imports it under **Publishing Studio › Progression**. It takes effect at once, without review. The names must match what the code reports.

```json
{
  "achievements": [
    { "apiName": "first-win", "name": "First win", "description": "Win a round.",
      "goal": { "stat": "wins", "threshold": 1 }, "writer": "server" },
    { "apiName": "secret-room", "name": "Behind the wall", "description": "Find the hidden room.",
      "hidden": true, "writer": "client" }
  ],
  "stats": [
    { "apiName": "wins", "name": "Rounds won", "kind": "int", "aggregation": "increment", "writer": "server" }
  ],
  "leaderboards": [
    { "apiName": "best-lap", "name": "Best lap", "order": "ascending", "format": "milliseconds",
      "rule": "keepBest", "writer": "server" }
  ]
}
```

| Key | Values |
|---|---|
| `apiName` | 1 to 64 characters: letters, digits, `_`, `-`, `.`; unique per kind |
| `name` | at most 64 characters |
| `description` (achievements) | at most 256 characters |
| `writer` | `client` (the game may report it) or `server` (only a dedicated server may) |
| `goal` (achievements, optional) | `stat` names a stat in this file, `threshold` > 0. A `server` achievement can't have a goal on a `client` stat |
| `hidden` (achievements, optional) | `true`: players see it only once unlocked |
| `kind` (stats) | `int` or `float` |
| `aggregation` (stats) | `increment` (added up), `max`, `min`, or `set` (the newest value) |
| `order` (leaderboards) | `descending` (high is good) or `ascending` (low is good, such as times) |
| `format` (leaderboards) | `number`, `milliseconds` or `seconds` |
| `rule` (leaderboards) | `keepBest` or `overwrite` |

At most 500 achievements, 200 stats and 100 leaderboards. Anything players compete for (scores, wins on servers) is `server`. Achievement icons are uploaded in the Studio afterwards; they are optional.

## 6. The build (`build/windows-x64/`)

- The packaged game as a **folder** (not a zip), for the platform slot `windows-x64` (others: `linux-x64`, `macos-arm64`, `macos-x64`). The Godot export, or the Unreal Shipping package. Leave out debug symbols: `.pdb` files, `.git/` and `Thumbs.db` are skipped anyway; a `.beaconboxignore` (gitignore syntax) in the folder leaves out more.
- Include the license notices the engine and the SDK require (Godot's MIT notice, the SDK's `THIRD-PARTY-NOTICES.txt`), for example in a `licenses/` folder.
- Settings for the upload form, written into the README:

| Field | Value |
|---|---|
| Version label | the game's version, such as `1.0.0` |
| Executable | the game's `.exe`, relative to the folder |
| Arguments, Working directory | usually empty |
| Extra process names | the process that really runs: the Godot `.exe`; for Unreal `<Project>-Win64-Shipping.exe` |
| Join arguments | empty when the game uses the SDK; otherwise for example `+connect {connect}` |
| Network version | the game's `net_version` |
| This build uses the BeaconBox SDK | ticked when it does; else **Join** in BeaconBox can't reach the running game |
| Patch notes | Markdown, for example `- First release on BeaconBox.` |

## 7. Cloud saves and multiplayer settings

- **Cloud saves:** tick *Keep players' saves in the cloud* when the game uses `cloud_write` or has save files. For save files, add up to 10 locations: a name, the system, the root folder (*Saved Games*, *Documents*, `%LOCALAPPDATA%`, `%APPDATA%` or *the game's folder*), the folder below it, the files to keep (patterns such as `*.sav`) and the files to leave out (such as `cache/**`). Find the real folder in the game's save code. Leave out caches, logs and graphics settings.
- **Multiplayer › Settings:** *Show a Servers tab* when there are registered servers; *Let friends join players on your servers* when friends should be able to follow. *Players can host in the game* when the game has a Host button, *Friends can join players on unregistered servers* when players may run its server without a key, and *Players can run listed servers* when players may put their own servers in the list, marked *Community*, with keys they create on the game's page. Say in the store text which UDP ports a host forwards.
- **Server keys** are created by the developer under *Multiplayer › Create a server key* and given to servers as `BEACONBOX_SERVER_KEY`. Never write a key into the release folder.

## 8. The dedicated server (`dedicated-server.md`, `server/`)

If the game has a dedicated server, write the texts of **Multiplayer › Dedicated server** and put the server and a Dockerfile and `docker-compose.yml` in `server/`:

| Field | Rule |
|---|---|
| Hosting guide | Markdown, at most 20,000 characters: what to open in the firewall, how to start it, how it appears in the Servers tab |
| Container images | at most 10, on the developer's own registry |
| Example docker-compose.yml | at most 20,000 characters; the key from `${BEACONBOX_SERVER_KEY}`, never written in |
| Ports | at most 20: port, protocol (UDP or TCP), purpose. The game port and the **query port** (pings), both UDP |
| Environment variables | at most 100: name, default, description, required, secret |
| Minimum hardware | OS, CPU, memory |

Regions a server can register in: `eu-north`, `eu-west`, `us-east`, `us-west`, `sa-east`, `asia-east`, `oceania`.

## 9. The developer's guide (`README.md`)

Number the steps in the Studio's order and name each field as the Studio does:

1. **Publishing Studio › New game:** the title.
2. **Store page:** the fields from `store-page.md`.
3. **Media:** a table "slot → file", then the carousel in order (the trailer first, then the screenshots), with captions.
4. **Builds › Upload new build › Choose build folder:** the folder, then the table of section 6.
5. **Progression › Definitions file:** `progression.json`.
6. **Cloud saves**, **Multiplayer › Settings** and **Dedicated server**, if they apply.
7. **Install the test build** from the library (it has a *Test build* badge) and play it once through BeaconBox.
8. **Submit:** the checklist must be complete; add a note to the reviewer with anything they need to test (a server address, a password, how to reach a feature). Staff review it; then the developer publishes it.

## 10. Check, then hand over

Run the checker on the folder and fix everything it reports:

```
python <this skill>/scripts/check_release.py release/<slug>-<version>
```

It needs Python 3 and Pillow (`pip install pillow`). It checks the images (format, size, ratio, the logo's transparency), the number of screenshots, the trailer's format, and `progression.json`. It can't judge whether the art is good or the texts are true: look at every image yourself, and read the texts once more against the game.

Then tell the developer where the folder is, what you generated and how, and what is still theirs to do (signing in, the server key, submitting).
