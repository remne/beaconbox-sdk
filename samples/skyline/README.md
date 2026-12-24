# Skyline

The sample game of the BeaconBox SDK for Unreal Engine: a race for 1 to 8 players over platforms high above a city.

You are a robot on one wheel. Jump from platform to platform, run along walls, dash over the gaps and pass every gate. Alone you race against the ghost of your best run.

There are two courses. **Cloudbreak**, at sunset, is the easy one. **Nightfall** has moving platforms, walls that come and go, lasers, boost pads and a loop. A laser costs you speed: jump over it or dash through it. What moves follows the clock of the race, so it is the same in every race and you can learn it.

## Try it

1. Open `Skyline.uproject` with Unreal Engine 5.9. It finds the plugin in `unreal/BeaconBox` of this repository and asks to build the C++ code. You need Visual Studio with the C++ tools.
2. Press **Play**.

| | Keyboard and mouse | Gamepad |
|---|---|---|
| Roll | W A S D | Left stick |
| Look | Mouse | Right stick |
| Jump, and jump off a wall | Space | A |
| Dash | Left Shift or right mouse button | X |
| Pause menu | Escape (Tab in the editor) | Menu |

The game works without BeaconBox, but then nothing is saved and there are no friends or servers. To see everything without BeaconBox, set the environment variable `BEACONBOX_SDK_MOCK` to `1` before you start the editor: the SDK then answers with made-up data.

## Where to look

All code that talks to BeaconBox is in `Source/Skyline/BeaconBox`, one small class for each feature. The rest of the game does not know the SDK. To use a feature in your own game, read its file and leave the rest.

| You want | Read | It uses |
|---|---|---|
| The player's name and picture | `BeaconBox/Profile` | `GetUser`, `IsAvailable`, `OnDisconnected` |
| A server list with ping and filters | `BeaconBox/ServerList` | `ListServers` |
| To join a server, also from BeaconBox or an invitation | `BeaconBox/Joining` | `JoinServer`, `OnJoinRequested`, `TakeJoinRequest` |
| Friends and invitations | `BeaconBox/Friends` | `ListFriends`, `InviteFriend` |
| A status text that friends see | `BeaconBox/Presence` | `SetRichPresence`, `ClearRichPresence` |
| A Join button for friends | `BeaconBox/OpenRace` | `SetJoinable`, `ClearJoinable` |
| Achievements and stats | `BeaconBox/Career` | `ReportProgress`, `ReportStat`, `UnlockAchievement`, `GetProgress` |
| Leaderboards | `BeaconBox/Leaderboard` | `SubmitScore`, `GetLeaderboard` |
| Cloud saves | `BeaconBox/GhostSaves` | `CloudWrite`, `CloudRead`, `CloudList`, `CloudDelete` |
| A dedicated server | `BeaconBox/RaceServer` and `Race/RaceMode` | `ABeaconBoxGameMode`, `UBeaconBoxServer` |
| To host a race for friends | `Menu/MenuMode` (`HostRace`), `Race/RaceHud` | A listen server, `OnHostUnreachable` |
| *Match in progress* while a race is on | `BeaconBox/RaceServer`, `BeaconBox/OpenRace` | `SetInMatch`, `SetJoinable` |
| Admins who kick runners and change the course | `Race/RacePlayer`, `Menu/AdminPage` | `IsAdmin` |
| A lobby before a series of races | `BeaconBox/Lobby`, `Menu/LobbyPage`, `Race/RaceSeries` | `CreateLobby`, `JoinLobby`, `SetLobbySettings`, `SetMemberValues`, `HostLobbyMatch`, `StartLobbyMatch`, the `OnLobby` events |

The classes in `BeaconBox` except `RaceServer` are game instance subsystems with the parent `BeaconBox/PlayerFeature`, which leaves them out on a dedicated server.

`JoinServer` gets a ticket and travels to the server. `ABeaconBoxGameMode` registers the server, checks the tickets, names the players and removes those who are banned. If your game connects players in another way, use `GetTicket` and the functions of `UBeaconBoxServer` yourself.

The rest of the game:

| | |
|---|---|
| `Race` | Rules, state, camera, display, sounds and the ghost |
| `Runner` | The robot: movement, look, effects and sounds |
| `Course` | The pieces of a course, its obstacles, the list of courses, and the traffic in the sky |
| `Menu`, `UI` | The menu in Slate, and what all its pages share |

## Host a race

Next to each course in **Courses**, **Host** starts a race that your friends join through BeaconBox: your game is the server, and you race in it. It needs the game's setting **Players can host in the game** under **Publishing Studio › Multiplayer**.

Friends reach you over the internet, so forward UDP ports `7777` and `7778` in your router to your computer. When a friend cannot reach you, the race says so. You are the admin: the pause menu has a page to send runners away and to go on to the next course.

Nobody can join during a race: friends see **Join** greyed out with *Match in progress* until the results. A race hosted this way does not count for the leaderboards, because only a server with a key reports who won.

## Race a series in a lobby

A lobby gathers friends before a series of three to five races, and is optional: everything above works without one. In **Lobby**, **Create a lobby** opens one that your friends join from your profile in BeaconBox; you can invite players there, or let anyone join, and then it is listed under **Open lobbies**.

The owner chooses the course, the number of races and whether two teams race, BLUE and GOLD. Everyone picks a team and says when they are ready. Then the owner starts:

- **Start on your PC:** your game is the server, as with **Host**, and BeaconBox sends everyone else to it. Each race gives points by place, 10 for the first down to 1 for the eighth, and the teams add up their runners' points. The courses take turns, and after the last race everyone is back in the lobby.
- **Start on** a server from the list: everyone is sent there and races as usual, without a series. **Leave** in the owner's pause menu takes everyone back to the lobby.

The lobby's settings (`course`, `races`, `teams`) and each member's values (`team`, `ready`) are the game's own text: BeaconBox keeps them and tells every member, but never reads them. `BeaconBox/Lobby` uses the plugin's functions directly; the plugin's online subsystem also offers lobbies as sessions, see its documentation.

## Run a server

Create a key under **Publishing Studio › Multiplayer** and set it as the environment variable `BEACONBOX_SERVER_KEY`. Not on the command line, because Unreal writes that to its log. Then:

```
UnrealEditor.exe <path>\Skyline.uproject /Game/Courses/Cloudbreak -server -log -ServerName="My server" -Region=eu-north
```

For the other course, write `/Game/Courses/Nightfall`.

| Option | Default | |
|---|---|---|
| `-ServerName` | `Skyline server` | Shown in the server list |
| `-Region` | `eu-north` | One of the regions in BeaconBox |
| `-MaxPlayers` | `8` | 1 to 8 |
| `-ServerAddress` | | Where players connect, if it is not the address that BeaconBox sees the server at. `127.0.0.1` for a test on one PC |
| `-port` | `7777` | UDP. The next port, also UDP, answers pings |
| `-AllowWithoutTicket` | | Lets anybody in, for tests on your own PC without a key. Not in shipping builds |
| `-Unlisted` | | Runs without a key, outside the server list. Needs `-GameId` |
| `-GameId` | | The game's ID from Publishing Studio, for `-Unlisted` |
| `-Admins` | | BeaconBox user IDs, separated by commas: they can send runners away and change the course |

Set a password with the environment variable `SKYLINE_SERVER_PASSWORD`.

**Without a key**, with `-Unlisted`, anyone can run a server, if the game's setting **Friends can join players on unregistered servers** is on. It is not in the server list. Players connect to its address, and their friends then see **Join** on them. It checks tickets with BeaconBox's public keys and reports no winners. Copy your user ID for `-Admins` from your profile in BeaconBox.

To build a server without the editor you need Unreal Engine from its source code; the version from the Epic Games Launcher cannot do it. The target is in `Source/SkylineServer.Target.cs`. Build, cook and package it with the engine's automation tool:

```
Engine\Build\BatchFiles\RunUAT.bat BuildCookRun -project=<path>\Skyline.uproject -server -noclient -serverplatform=Win64 -serverconfig=Development -build -cook -stage -pak -archive -archivedirectory=<output folder>
```

It builds the editor for the cook, so the first build takes a few hours. The server is `WindowsServer\SkylineServer.exe` in the output folder, and it takes the options above. Players can only join it from a game built with the same engine version: an engine built from source reports changelist 0, and Unreal turns away players whose changelist differs. Build the game with the same engine, or give the server `-networkversionoverride=<changelist>` with the changelist of the players' engine (`Engine\Build\Build.version`).

## Achievements and leaderboards

The definitions are in `progression.json`. Import the file under **Publishing Studio › Progression** of your own game.

Each item says who may write it. Skyline's server reports who won, because a player's game could lie about that. The player's own game reports the rest, to show how it is done and because it also works alone. In a game where the leaderboard matters, let only the server write it.

## Change the looks

The models are in `Models/Skyline.blend`. The scripts in `Tools` made them, the materials, the effects, the signs and the sounds, and they build the courses too. `Tools/build_courses.py` replaces both levels, so do not run it after you changed a level by hand.

The fonts are Chakra Petch, with the license in `Fonts/OFL.txt`.
