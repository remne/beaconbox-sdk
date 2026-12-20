# BeaconBox SDK

The SDK tells a game who is playing, lets players find and join its servers, and lets dedicated servers check who connects. The game keeps its own networking: BeaconBox carries no gameplay traffic.

| You use | Read |
|---|---|
| Godot | [godot.md](godot.md), and the sample game in [samples/beacon-rush](../samples/beacon-rush/README.md) |
| Unreal Engine | [unreal.md](unreal.md), and the sample game in [samples/skyline](../samples/skyline/README.md) |
| Any other engine | [c-api.md](c-api.md), a plain C interface |

## The parts

- **The game** talks to the BeaconBox client on the same PC, over a named pipe. It never signs in itself and never sees a password or a session token.
- **The BeaconBox client** asks the backend for the game.
- **A dedicated server** talks to the backend directly, with a server key.

The address of BeaconBox is part of the library. If it ever changes, there will be a new version of the SDK.

## Server keys

Create one under **Publishing Studio › Multiplayer** and give it to your servers as `BEACONBOX_SERVER_KEY`. It is shown once.

Never ship a key with the game: whoever has it can register servers for you. If one leaks, revoke it. Its servers are disconnected at once.

## Tickets: who is connecting

1. The player's game asks for a ticket. It is signed by BeaconBox and valid for 5 minutes, for one game and, if you name it, one server.
2. The game sends the ticket to your server in its first message.
3. The server passes it to the SDK. It checks the signature, the game, the server and the time, and accepts each ticket once. Then it answers with the player's ID and gamer tag.

Let nobody play before that answer. A name or ID that the game sends by itself proves nothing.

## The server list

A running server registers with its name, region, map, mode, player limit and two UDP ports: one for the game, and the **query port**, where the SDK answers pings. Both must be reachable for players.

Players see the server in your game, if you ask the SDK for the list, and on the game page in BeaconBox, if **Show a Servers tab** is on in the Studio.

BeaconBox only shows that a server has a password. Checking it is the server's job.

## `net_version`

A text you choose, such as `7`. Servers are only shown to players whose build has the same value. Change it whenever old and new builds can't play together, and set the same value:

- in the server's registration
- in the upload form of the build, as **Network version**

## Joining from BeaconBox

A player can press **Join** in BeaconBox before or while the game runs.

- **With the SDK**, the game gets a *join requested* event with the address and the server's ID, also right after a start. Tick **This build uses the BeaconBox SDK** when you upload.
- **Without it**, enter **Join arguments** for the build, such as `+connect {connect}`. They are added when the game starts; `{connect}` becomes `host:port`. A running game can't be reached this way.

## Joining a friend

A player presses **Join** on a friend, or accepts an invite. BeaconBox installs or updates the game if needed and then sends the same join as above. The friend needs a session that is open:

- **On your registered servers**, without code: tick **Let friends join players on your servers** under **Publishing Studio › Multiplayer**. BeaconBox knows the address and the number of players.
- **With code:** call `set_joinable` with the address, the players and places, and whether there is a password. Call `clear_joinable` when the session closes. It also closes when the game ends.

Friends don't see the address before they join, and each player decides who can join them. If both builds have a `net_version`, they must be the same; BeaconBox offers the update first.

## Cloud saves

BeaconBox downloads a player's saves before the game starts and uploads them after it ends. There are two ways, and a game may use both.

- **Without code:** name the folders your game saves to under **Publishing Studio › Cloud saves**, and turn cloud saves on there. Leave out caches, logs and settings of the graphics card.
- **With code:** `cloud_write`, `cloud_read`, `cloud_delete` and `cloud_list` work on files that BeaconBox keeps for you. They need no folder in the Studio, only cloud saves to be on.

Things to know:

- The calls read and write files on this PC, so they are quick and also work offline. The upload comes after the game ended.
- Each player has 100 MB per game, unless the server's operators chose another limit. Saves beyond it stay on the PC, and the player is told.
- Paths are relative, with `/` between folders, and must be valid file names on Windows.
- If a player played on two PCs without a sync in between, BeaconBox asks which saves to keep. The game doesn't see this.

## Achievements, stats and leaderboards

Define them under **Publishing Studio › Progression**, then report them by their API name. Nothing has to be released with a build: changes there count at once.

- **Stats** are numbers. Each says how values combine: the newest one, the highest, or added up.
- **Achievements** are unlocked by a call, or by themselves when a stat reaches a goal. An unlocked achievement stays unlocked, and reporting it again does nothing.
- **Leaderboards** keep a score per player: the best one or the newest.

Who may write is part of each definition. Items **written by servers only** are refused when a game client reports them, so use that for anything players compete for, and report it from your dedicated server. A player can change what runs on their own PC.

Things to know:

- A report goes out at once. When BeaconBox is out of reach it answers `queued`, waits on the PC, and is sent later in the same order.
- The answer lists what was refused and why. One bad item doesn't stop the others.
- Report at moments that matter, such as the end of a round, and several things in one call. Not every frame.
- Players choose who sees them on leaderboards: everyone (the default), friends or nobody. Ranks still count everyone.
- Members of the game's team can delete their own progress in the Studio, to test again.

## Without BeaconBox

A game that was not started by BeaconBox gets no connection, and should still run. For development, the SDK can answer with made-up players and servers: set `BEACONBOX_SDK_MOCK=1`. Any achievement, stat or leaderboard name works then. Cloud saves last until the game ends; to keep them, set `BEACONBOX_CLOUD_DIR` to a folder. To try joining a friend too, set `BEACONBOX_SDK_MOCK_JOIN` to an address such as `127.0.0.1:7777`: the game gets the *join requested* event for it at the start.
