# Skills for AI assistants

These folders teach an AI coding assistant to add BeaconBox to your game and to make what you need to publish it. Each is an [Agent Skill](https://agentskills.io): a `SKILL.md` with instructions, which assistants such as Claude Code load when your request needs it.

| Skill | What it does |
|---|---|
| [beaconbox-godot](beaconbox-godot/SKILL.md) | Adds the SDK to a Godot 4 game |
| [beaconbox-unreal](beaconbox-unreal/SKILL.md) | Adds the SDK to an Unreal Engine 5 C++ game |
| [beaconbox-publishing](beaconbox-publishing/SKILL.md) | Makes the store page, images, screenshots, trailer, `progression.json` and the build settings, checks them, and writes your steps in the Publishing Studio |

## Install

Copy the skills you need into your game project:

```
<your game>/.claude/skills/beaconbox-godot/
<your game>/.claude/skills/beaconbox-publishing/
```

Or into `~/.claude/skills/` to have them in every project. Other assistants that read Agent Skills have their own folder for them; see their documentation.

Then ask, for example: *"Add BeaconBox to this game, with a server list and cloud saves."* or *"Prepare everything to publish this game on BeaconBox."*

## Good to know

- The skills read the guides in [docs](../docs) and the sample games of the version they find or clone, so the assistant follows the same version as your SDK.
- You still publish yourself: the assistant prepares a folder and a step-by-step guide; you sign in, upload, create server keys and submit.
- The checker of the publishing skill needs Python 3 and Pillow (`pip install pillow`).
- Look at what the assistant made. It can check sizes and formats, not whether the art is good or the texts are true.
