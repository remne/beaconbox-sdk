---
name: beaconbox-godot
description: Adds BeaconBox support to a Godot 4 game with the BeaconBox SDK - the player's name, rich presence, a server list and joining, friends who join, cloud saves, achievements, stats, leaderboards and dedicated servers that check who connects. Use when a Godot project should run on BeaconBox, or when the user asks for BeaconBox, the BeaconBox SDK or the addon in a Godot game. For the store page, media and the other material for publishing, use the beaconbox-publishing skill afterwards.
---

# BeaconBox in a Godot game

You add BeaconBox to the user's Godot game. The SDK's own guides are the reference for the API; this skill says how to go about it and what must not go wrong. Read the guides; don't guess names of functions or signals.

## 1. Get the SDK

The SDK is the repository `https://github.com/remne/beaconbox-sdk`. Each version is a tag such as `v0.2.1`.

1. Look for a checkout first: a folder with `godot/addons/beaconbox/plugin.cfg` and `docs/godot.md`, in the project, next to it, or where the user says.
2. Otherwise clone the newest tag into a folder **outside** the game project:
   ```
   git ls-remote --tags https://github.com/remne/beaconbox-sdk.git
   git clone --depth 1 --branch v<newest> https://github.com/remne/beaconbox-sdk.git
   ```
   If that fails, ask the user where their copy of the SDK is.
3. Use a tag, never `main`: `main` may hold sample changes that need an unreleased version.

From here on, `<sdk>` is that folder.

## 2. Read before you change anything

| Read | For |
|---|---|
| `<sdk>/docs/README.md` | How BeaconBox works: tickets, the server list, `net_version`, joining, cloud saves, progression rules, running without BeaconBox |
| `<sdk>/docs/godot.md` | The Godot API, with an example for every feature |
| `<sdk>/samples/beacon-rush/` | A complete game that uses all of it. `scripts/main.gd` (start as server or client, join, presence), `menu.gd` (server list), `career_save.gd` (cloud saves), `round_report.gd` (achievements, stats, scores), `server_options.gd` (server settings from the command line), `deploy/` (Docker) |
| `<sdk>/godot/addons/beaconbox/session.gd` | How joining and the ticket check work, if the game has its own networking |

For a call the guide shows only in passing, look at how Beacon Rush uses it; the server-side signals (`server_registered`, `server_unreachable`, `server_refused`, `server_closed`, `player_progress_reported`, `player_progress_failed`) are all connected in its `main.gd`.

## 3. Look at the game, then agree on the scope

Find out from the project, without asking:

- The Godot version (`config/features` in `project.godot`): it must be **4.7 or later**. Players need **Windows**; dedicated servers run on Windows or Linux (x64).
- How it does multiplayer: Godot's high-level multiplayer (ENet, `@rpc`, `MultiplayerSpawner`), something else, or none.
- How and where it saves, what it counts (wins, scores, unlocks), and where its menus and the main scene are.

Then tell the user in a few lines what you will add, and ask only what the project can't tell you: for example whether there will be dedicated servers, or which achievements they want. A sensible default for a game with online play is: the player's name, rich presence, the server list with joining, friends who join, cloud saves of the save files, and the stats and achievements the game already tracks.

## 4. Install

1. Copy `<sdk>/godot/addons/beaconbox` to `res://addons/beaconbox` (the whole folder, with `bin/`).
2. Turn the plugin on. In the editor that is **Project › Project Settings › Plugins**. Editing `project.godot` by hand, add both:
   ```ini
   [autoload]
   BeaconBox="*res://addons/beaconbox/beacon_box.gd"
   BeaconBoxSession="*res://addons/beaconbox/session.gd"

   [editor_plugins]
   enabled=PackedStringArray("res://addons/beaconbox/plugin.cfg")
   ```
   Keep entries that are already in those sections.
3. Commit the addon with the game, also `bin/`: the export needs the libraries.

## 5. Add the features

Follow `docs/godot.md` for each. These rules are where integrations go wrong:

- **The game must run without BeaconBox.** Started any other way, requests return `0` and no signal comes. Never wait for BeaconBox before showing the menu or starting single player. Show a hint such as "Start the game from BeaconBox to see servers" where a feature needs it.
- **Requests are asynchronous.** Each call returns a request number; the answer is a signal with that number, or `request_failed(request, code, message)`. Match the number. Connect the signals once, in `_ready`.
- **The player's name** comes from `BeaconBox.get_user()` and `logged_in`. Don't add a login, a name field or a password: BeaconBox has signed the player in.
- **Joining:** connect `BeaconBox.join_requested` to the function that joins (`BeaconBoxSession.join`), in the script that lives from the start: the request may be what started the game. That one connection also covers friends who join and invites.
- **Dedicated servers, with Godot's multiplayer:** use `BeaconBoxSession.host(registration)` on the server and `BeaconBoxSession.join(...)` on the client. The session sends the ticket and checks it; a peer counts only after `player_joined`. Spawn players there, not in `peer_connected`.
- **Dedicated servers, with other networking:** the client calls `BeaconBox.get_ticket(server_id)` and sends the ticket in its first message; the server calls `BeaconBox.player_joined(ticket)` and lets the player in only after `player_verified` for that request. Disconnect on `player_rejected` and on `player_refused(user_id)`; call `player_left(user_id)` when they leave. Never trust a name or ID that a client sends by itself.
- **The server key** comes only from the environment variable `BEACONBOX_SERVER_KEY`. Never put it in the project, in an export, in a file in the repository or on a command line.
- **`net_version`:** put one constant in the code, use it in the server registration, and tell the user to enter the same value as *Network version* when they upload the build. Change it when old and new builds can't play together.
- **Cloud saves:** if the game writes save files, the folder setting in the Studio may be enough and needs no code. With `cloud_write`/`cloud_read`: code `10` means "no such file", so start fresh; for any other failure keep the local save and **never overwrite a save with an empty one**.
- **Achievements, stats, leaderboards:** define them in a `progression.json` (the beaconbox-publishing skill has the format) and report them by API name at moments that matter, several in one `report_progress` call, not every frame. Anything players compete for is `"writer": "server"` and reported by the dedicated server with `report_player_progress`; the game client can't write it.
- **Rich presence** says what the player does, in a few words ("In the menu", "Harbor, 3 of 8 players"). Update it when that changes, not every frame.
- **Friends joining a session that is not on a registered server:** call `set_joinable` with the address players connect to, and `clear_joinable` when the session ends.
- **A game where one player hosts:** `BeaconBoxSession.host_for_friends(port, max_players)` instead of a self-made `ENetMultiplayerPeer.create_server`. Connect `BeaconBox.host_unreachable` and tell the player to forward UDP `port` and `port + 1` (`README.md`, *Servers run by players*). Needs *Players can host in the game* in the Studio.
- **Servers that run without a key:** `BeaconBoxSession.host_unlisted(registration, game_id)` when `BEACONBOX_SERVER_KEY` is missing. Needs *Friends can join players on unregistered servers*.
- **Match in progress:** if the server takes nobody during a match, `BeaconBoxSession.set_in_match(true)` when it starts and `false` when it waits again; refuse joins in between.
- **The server list** marks community servers with `operator`; show it next to the name.
- **LAN games:** finding games on the local network stays the game's own code, with `PacketPeerUDP` broadcasts (`docs/godot.md`, *Games on the same network*). Don't route it through BeaconBox; friends on the same network who join a host reach it there by themselves.
- **LAN parties without the internet:** only if the developer wants it, set `BeaconBoxSession.allow_unverified_lan = true` (off by default). Players from the local network then join without a ticket while BeaconBox is offline. Check `BeaconBoxSession.is_verified(peer_id)` before anything that must be true, such as reporting a win (`docs/godot.md`, *Games on the same network*).
- **Admins:** check `BeaconBoxSession.is_admin(peer_id)` on the server before a kick or a map change that a client asks for, never a flag the client sends. Admins come from `--admins=` after `--`.

**Optional: lobbies.** Only when the game needs a group that gathers before a match (teams, a mode vote, several matches in a row) and the user agrees; hosting and Join friend work without them (`README.md`, *Lobbies (optional)*; `docs/godot.md`):

- Put the lobby in a script of its own, as Beacon Rush's `lobby_screen.gd`, and keep the simple path working without it.
- Connect `lobby_join_requested` to `join_lobby` next to `join_requested`: Join on a friend in a lobby comes this way.
- Draw the screen from `lobby_changed` (the whole lobby); use the single signals only for messages and sounds. Settings and values are text: write `"yes"` and `"1"`, never assume other types come back.
- Only the owner changes settings, kicks and starts. On the owner's PC: `BeaconBoxSession.host_lobby_match(...)`, which sends everyone else `lobby_match_started` (not the owner). On a dedicated server: `start_lobby_match(connect, server_id, ...)`, which reaches everyone. Members connect in `lobby_match_started` with `BeaconBoxSession.join`. If BeaconBox refuses a hosted match, `BeaconBoxSession.lobby_match_failed(message)` follows and hosting has stopped: take the owner back to the lobby, never start the match alone.
- After the match the owner calls `end_lobby_match`; everyone gets `lobby_match_ended` and goes back to the lobby screen. Handle `lobby_left` (reasons `left`, `kicked`, `idle`, `gone`) by showing the menu.

Keep BeaconBox calls in a few small scripts (as Beacon Rush does), not spread over the game.

## 6. Test

- **In the editor**, the SDK answers with made-up data. Outside it, set `BEACONBOX_SDK_MOCK=1`. Any achievement or stat name works then. To keep cloud saves between runs, set `BEACONBOX_CLOUD_DIR` to a folder; to try joining, set `BEACONBOX_SDK_MOCK_JOIN=127.0.0.1:7777`.
- **A server without BeaconBox:** `BeaconBoxSession.host_unverified(port, max_players)`. Only the same machine can connect. Offer it behind a command-line option, as Beacon Rush's `--unverified`, never as the default.
- Run the game **without** BeaconBox and without the mock too: everything that doesn't need BeaconBox must still work.
- Run the project's own tests, if it has any.

## 7. Build for BeaconBox

- **The game:** export the Windows preset. The addon's library is exported with it. The upload is the **folder** of the export (the `.exe`, its `.pck` and `beaconbox_godot.dll`), not a zip.
- **The dedicated server:** export the same project for Linux (or Windows) and start it with `--headless`. `<sdk>/samples/beacon-rush/deploy/` has a Dockerfile and a compose file to adapt. Both UDP ports (game and query) must be reachable.
- The launch settings for the upload: the executable is the exported `.exe`, the extra process name is the same `.exe`, **Network version** is your `net_version`, and **This build uses the BeaconBox SDK** is ticked.

## 8. Then: the material for publishing

Use the **beaconbox-publishing** skill to make the store page texts, the images, the trailer, `progression.json`, the build and server settings, and a guide for the user's steps in the Publishing Studio.

## Done when

- [ ] The game starts and plays without BeaconBox, with the mock, and from BeaconBox.
- [ ] No login or name entry of its own; the name comes from BeaconBox.
- [ ] `join_requested` is connected from the start.
- [ ] A dedicated server lets nobody play before the ticket check; the key comes from the environment only.
- [ ] One `net_version` constant, used in the registration.
- [ ] Saves are never overwritten with empty data after a failed read.
- [ ] Every reported API name exists in `progression.json`, with the right writer.
- [ ] The user knows what to enter in the Publishing Studio (from the beaconbox-publishing skill).
