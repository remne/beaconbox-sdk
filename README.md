# BeaconBox SDK

Connects your game to [BeaconBox](https://beaconbox.remne.tech): who is playing, friends, joining a server with one click, achievements, leaderboards and cloud saves. Dedicated servers register themselves and check who connects.

Your game keeps its own networking. BeaconBox carries no gameplay traffic.

## What is in here

| Folder | |
|---|---|
| [`godot/addons/beaconbox`](godot/addons/beaconbox) | The add-on for Godot 4.7 and later |
| [`unreal/BeaconBox`](unreal/BeaconBox) | The plugin for Unreal Engine 5.9 |
| [`c`](c) | The C header and the libraries, for any other engine |
| [`docs`](docs/README.md) | How everything works, for Godot, Unreal Engine and C |
| [`samples/beacon-rush`](samples/beacon-rush/README.md) | A complete multiplayer game in Godot, with its dedicated server |
| [`samples/skyline`](samples/skyline/README.md) | A complete multiplayer game in Unreal Engine, with its dedicated server |
| [`skills`](skills/README.md) | Skills for AI assistants: add BeaconBox to a Godot or Unreal game, and prepare what you need to publish it |
| [`changelog`](CHANGELOG.md) | What changed in each version |

**Platforms:** Windows x64 for players; Windows x64 and Linux x64 for dedicated servers.

## Get it

Each version is a tag, such as `v0.4.1`. Download it from the tags page, or clone it:

```
git clone --branch v0.4.1 https://github.com/remne/beaconbox-sdk.git
```

Use a tagged version in your game: the `main` branch may hold changes to the sample that come after it.

- **Godot:** copy `godot/addons/beaconbox` into your project and continue with [Godot](docs/godot.md).
- **Unreal Engine:** copy `unreal/BeaconBox` into your project's `Plugins` folder and continue with [Unreal Engine](docs/unreal.md).
- **Other engines:** use the header and the library in `c` and continue with [the C interface](docs/c-api.md).
- **With an AI assistant:** copy the skills from [`skills`](skills/README.md) into your project and ask it to add BeaconBox.

## Before you start

- You need a game in BeaconBox's **Publishing Studio**. Server keys, achievements and leaderboards are set up there.
- The SDK works with BeaconBox only. Its address is part of the library and is not an option.

## Versions

Versions follow [semantic versioning](https://semver.org). While the first number is 0, a new second number can change functions; the changelog then says what to do.

## License

Free to use and to ship with games that use BeaconBox. See [LICENSE.md](LICENSE.md). The samples have the [MIT license](samples/LICENSE), so you may reuse their code anywhere. Third-party software in the libraries is listed in [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).
