---
name: beaconbox-unreal
description: Adds BeaconBox support to an Unreal Engine 5 C++ game with the BeaconBox plugin - the player's name, rich presence, a server list and joining, friends who join, cloud saves, achievements, stats, leaderboards and dedicated servers that check who connects, through UBeaconBoxSubsystem and ABeaconBoxGameMode or through the Online Subsystem. Use when an Unreal project should run on BeaconBox, or when the user asks for BeaconBox, the BeaconBox SDK or the BeaconBox plugin in an Unreal game. For the store page, media and the other material for publishing, use the beaconbox-publishing skill afterwards.
---

# BeaconBox in an Unreal Engine game

You add BeaconBox to the user's Unreal game. The SDK's own guides and headers are the reference for the API; this skill says how to go about it and what must not go wrong. Read them; don't guess names of functions, delegates or structs.

## 1. Get the SDK

The SDK is the repository `https://github.com/remne/beaconbox-sdk`. Each version is a tag such as `v0.2.1`.

1. Look for a checkout first: a folder with `unreal/BeaconBox/BeaconBox.uplugin` and `docs/unreal.md`, in the project, next to it, or where the user says. A copy may already be in the project's `Plugins/BeaconBox`; check its `VersionName` in `BeaconBox.uplugin`.
2. Otherwise clone the newest tag into a folder **outside** the game project:
   ```
   git ls-remote --tags https://github.com/remne/beaconbox-sdk.git
   git clone --depth 1 --branch v<newest> https://github.com/remne/beaconbox-sdk.git
   ```
   If that fails, ask the user where their copy of the SDK is.
3. Use a tag, never `main`. Use **0.2.1 or later**: older versions don't compile in the Shipping configuration.

From here on, `<sdk>` is that folder.

## 2. Read before you change anything

| Read | For |
|---|---|
| `<sdk>/docs/README.md` | How BeaconBox works: tickets, the server list, `net_version`, joining, cloud saves, progression rules, running without BeaconBox |
| `<sdk>/docs/unreal.md` | The plugin: install, every feature with an example, the dedicated server, the Online Subsystem |
| `<sdk>/unreal/BeaconBox/Source/BeaconBox/Public/` | The API: `BeaconBoxSubsystem.h` (the player's side), `BeaconBoxGameMode.h` and `BeaconBoxServer.h` (the server), `BeaconBoxTypes.h` (structs, errors, delegates). Their comments are the documentation |
| `<sdk>/samples/skyline/` | A complete game that uses all of it, one small class per feature in `Source/Skyline/BeaconBox/`; `README.md` there maps each feature to its file |

## 3. Look at the game, then agree on the scope

Find out from the project, without asking:

- The engine version (`EngineAssociation` in the `.uproject`): the plugin is for **Unreal Engine 5.9**. The project needs **C++** (a `Source` folder and a `.Build.cs`); a Blueprint-only project must get a C++ module first, and the requests have no Blueprint nodes. Players need **Windows**; dedicated servers run on Windows or Linux (x64).
- Whether it already uses Unreal's online interfaces (`IOnlineSubsystem`, `Online::GetSessionInterface`, `DefaultPlatformService` in `DefaultEngine.ini`). Then the **Online Subsystem** of the plugin fits best (`docs/unreal.md`, *The Online Subsystem*). Otherwise use **`UBeaconBoxSubsystem` and `ABeaconBoxGameMode`**.
- Its game mode and how players connect (dedicated server, listen server, single player), its `USaveGame` classes, and what it counts.

Then tell the user in a few lines what you will add, and ask only what the project can't tell you: for example whether there will be dedicated servers, or which achievements they want. A sensible default for a game with online play is: the player's name, rich presence, the server list with joining, friends who join, cloud saves, and the stats and achievements the game already tracks.

## 4. Install

1. Copy `<sdk>/unreal/BeaconBox` to the project's `Plugins/BeaconBox`.
2. Enable it in the `.uproject`: add `{ "Name": "BeaconBox", "Enabled": true }` to `Plugins`, keeping the entries that are there.
3. Add `"BeaconBox"` to `PublicDependencyModuleNames` in the game module's `.Build.cs`.
4. Regenerate the project files and build the editor target (`<Project>Editor`, Development Editor, Win64). Fix compile errors before going on.

Unreal compiles the plugin with the game and packages its library with it; there is nothing to copy by hand.

## 5. Add the features

Follow `docs/unreal.md` for each. These rules are where integrations go wrong:

- **The game must run without BeaconBox.** Started any other way, requests fail with `NotLaunched`. Never wait for BeaconBox before showing the menu or starting single player. `IsAvailable()` tells whether it is there; `OnDisconnected` tells when it is gone.
- **Requests are asynchronous.** Each calls its delegate once, on the game thread. Bind with `CreateWeakLambda(this, ...)` or `CreateUObject`, so a destroyed widget or object is never called. Check `Result.IsOk()`.
- **The player's name** comes from `GetUser`. Don't add a login, a name field or a password: BeaconBox has signed the player in.
- **Joining:** `JoinServer` gets the ticket and travels. Bind `OnJoinRequested` **and** call `TakeJoinRequest` once at start: the request may be what started the game. That covers friends who join and invites too. Errors after the travel come from Unreal (`GEngine->OnNetworkFailure()`).
- **Dedicated servers:** make the game mode a child of `ABeaconBoxGameMode` and set `ServerInfo` (name, region, mode, max players, `NetVersion`) in its constructor or in `PrepareServerInfo`. It registers the server, checks every ticket, applies the password and the player limit, names players and removes banned ones. If the game mode must keep another parent (for example `AGameMode`), call the functions of `UBeaconBoxServer` from it as the comments in `BeaconBoxServer.h` say.
- **Progress on the server:** report for a player with `UBeaconBoxServer::Get()->ReportProgress(Player.UserId, Report)` after `FindPlayer(Controller, Player)`. Anything players compete for is `"writer": "server"` in `progression.json` and reported this way only.
- **The server key** comes only from the environment variable `BEACONBOX_SERVER_KEY`. Never put it in an `.ini`, in the project, in a package, in the repository or on the command line (Unreal writes the command line to its log).
- **`bAllowWithoutTicket`** is for local tests only. Leave it `false` in code that ships; Play in the editor lets players in anyway.
- **`net_version`:** one constant, used as `ServerInfo.NetVersion`. Tell the user to enter the same value as *Network version* when they upload the build. Change it when old and new builds can't play together.
- **Cloud saves:** for a `USaveGame`, `UGameplayStatics::SaveGameToMemory` → `CloudWrite`, and `CloudRead` → `LoadGameFromMemory`. `EBeaconBoxError::NotFound` means "no such file", so start fresh; for any other failure keep the local save and **never overwrite a save with an empty one**. If the game only writes save files, the folder setting in the Studio may be enough and needs no code.
- **Achievements, stats, leaderboards:** define them in a `progression.json` (the beaconbox-publishing skill has the format) and report them by API name at moments that matter, several in one `FBeaconBoxReport`, not every frame.
- **Rich presence** says what the player does, in a few words. Update it when that changes, not every tick.
- **Friends joining a session that is not on a registered server:** `SetJoinable` with the address players connect to, and `ClearJoinable` when it ends.
- **A game where one player hosts:** open the level with `?listen` under an `ABeaconBoxGameMode` (or `CreateSession` with the Online Subsystem). Bind `OnHostUnreachable` and tell the player to forward UDP to the game's port and the one after it (`README.md`, *Servers run by players*). Needs *Players can host in the game* in the Studio.
- **Servers that run without a key:** `bRunWithoutKey = true` and the game's ID in `[OnlineSubsystemBeaconBox] GameId` or `-GameId=`. Needs *Friends can join players on unregistered servers*.
- **Match in progress:** if the server takes nobody during a match, `UBeaconBoxServer::Get()->SetInMatch(true)` when it starts and `false` when it waits again, and refuse joins in between (in `PreLogin`).
- **The server list** marks community servers with `Server.Operator`; show it next to the name.
- **LAN games:** keep Unreal's LAN sessions (`bIsLANMatch`, `bIsLanQuery`); the BeaconBox Online Subsystem passes them to Unreal's own LAN helper. Friends on the same network who join a host reach it there by themselves.
- **LAN parties without the internet:** only if the developer wants it, set `bAllowUnverifiedLan = true` on the game mode (off by default). Players from the local network then join without a ticket while BeaconBox is offline. Check `IsVerified(Controller)` before anything that must be true, such as reporting a win (`docs/unreal.md`, *Hosting a game for friends*).
- **Admins:** check `UBeaconBoxServer::Get()->IsAdmin(Controller)` in the server RPC before a kick or a map change, never a flag the client sends. Admins come from `-Admins=`.

**Optional: lobbies.** Only when the game needs a group that gathers before a match (teams, a series of matches) and the user agrees; hosting and Join friend work without them (`README.md`, *Lobbies (optional)*; `docs/unreal.md`):

- Put the lobby in a class of its own, as Skyline's `BeaconBox/Lobby`, and keep the simple path working without it. A game that uses Online Subsystem sessions can use `bUseLobbiesIfAvailable` instead (`docs/unreal.md`).
- `OnJoinRequested` with a `LobbyId` means **Join** on a friend in a lobby: call `JoinLobby`, not `JoinServer`.
- Draw the screen from `OnLobbyChanged` or `GetLobby` (the whole lobby); use the single events only for messages. Settings and values are text.
- Only the owner changes settings, kicks and starts. On the owner's PC: open the level with `?listen`, then `HostLobbyMatch(port, query port, ...)` once the server is ready; everyone else gets `OnLobbyMatchStarted` (not the owner). On a dedicated server: `StartLobbyMatch(Connect, ServerId, ...)`, which reaches everyone. Members join the match's address with `JoinServer`. If `HostLobbyMatch` fails (for example, the game allows no listen servers), nobody was sent to the owner: leave the level and take the owner back to the lobby with the message.
- After the match the owner calls `EndLobbyMatch`; everyone gets `OnLobbyMatchEnded` and goes back to the lobby. Handle `OnLobbyLeft` (`Left`, `Kicked`, `Idle`, `Gone`).

Keep BeaconBox calls in a few small classes (as Skyline does in `Source/Skyline/BeaconBox`), not spread over the game. Features that only players have can be game instance subsystems that a dedicated server leaves out, like Skyline's `PlayerFeature`.

## 6. Test

- Set `BEACONBOX_SDK_MOCK=1` before starting the editor: the requests then get made-up answers. To keep cloud saves between runs, set `BEACONBOX_CLOUD_DIR`; to try joining, set `BEACONBOX_SDK_MOCK_JOIN=127.0.0.1:7777`.
- Run it **without** BeaconBox and without the mock too: everything that doesn't need BeaconBox must still work.
- A server from the editor, with the Launcher version of the engine:
  ```
  UnrealEditor.exe <path>\<Project>.uproject /Game/<Map> -server -log
  ```
- Run the project's automation tests, if it has any.

## 7. Build for BeaconBox

- **The game:** package Win64 in **Shipping** (the editor's *Package Project*, or `RunUAT BuildCookRun -platform=Win64 -clientconfig=Shipping -cook -stage -pak -archive`). Upload the **folder** of the package. Debug symbols (`.pdb`) are left out of the upload by default; keep them yourself for crash reports.
- **The launch settings** for the upload: the executable is `<Project>.exe`; the extra process name is **`<Project>-Win64-Shipping.exe`**, the real game process that `<Project>.exe` starts; **Network version** is your `net_version`; **This build uses the BeaconBox SDK** is ticked.
- **A dedicated server** needs a `<Project>Server.Target.cs` and Unreal built **from source**: the Launcher version can't build server targets. `<sdk>/docs/unreal.md` (*Building the server*) has the target, the `RunUAT BuildCookRun -server -noclient` command and the network version rule: build the game with the same engine, or start the server with `-networkversionoverride=`. Never build the whole editor of the source engine; the command builds only what is needed. Without a source engine, run the server from the editor as above and tell the user so.

## 8. Then: the material for publishing

Use the **beaconbox-publishing** skill to make the store page texts, the images, the trailer, `progression.json`, the build and server settings, and a guide for the user's steps in the Publishing Studio.

## Done when

- [ ] The project builds in Development Editor and in Shipping.
- [ ] The game starts and plays without BeaconBox, with the mock, and from BeaconBox.
- [ ] No login or name entry of its own; the name comes from `GetUser`.
- [ ] `OnJoinRequested` is bound and `TakeJoinRequest` is called at start.
- [ ] A dedicated server lets nobody play before the ticket check; the key comes from the environment only; `bAllowWithoutTicket` is off.
- [ ] One `net_version` constant, used in `ServerInfo`.
- [ ] Saves are never overwritten with empty data after a failed read.
- [ ] Every reported API name exists in `progression.json`, with the right writer.
- [ ] The user knows what to enter in the Publishing Studio (from the beaconbox-publishing skill).
