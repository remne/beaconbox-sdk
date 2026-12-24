# BeaconBox in Unreal Engine

Needs Unreal Engine 5.9 and a C++ project. Players need Windows; dedicated servers run on Windows and Linux (x64).

The sample game [Skyline](../samples/skyline/README.md) uses everything on this page, with one small file for each feature.

## Install

1. Copy `unreal/BeaconBox` into your project's `Plugins` folder.
2. Enable it in your `.uproject`:
   ```json
   "Plugins": [ { "Name": "BeaconBox", "Enabled": true } ]
   ```
3. Add the module to your game's `Build.cs`:
   ```csharp
   PublicDependencyModuleNames.Add("BeaconBox");
   ```

Unreal compiles the plugin with your game and packages the library with it.

## Two ways to use it

- **`UBeaconBoxSubsystem`** and **`ABeaconBoxGameMode`**: few functions, nothing to set up. Use them in a new game. This page is about them.
- **The Online Subsystem**: for a game that already uses Unreal's online interfaces. See [below](#the-online-subsystem).

The requests are for C++. They have no Blueprint nodes.

## The player

```cpp
#include "BeaconBoxSubsystem.h"

UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
BeaconBox->GetUser(FBeaconBoxUserRead::CreateWeakLambda(this, [this](const FBeaconBoxResult& Result, const FBeaconBoxUser& User)
{
	if (Result.IsOk())
	{
		ShowName(User.GamerTag);
	}
}));
BeaconBox->SetRichPresence(TEXT("In the menu"));
```

Every request calls its delegate once, on the game thread, and never before the request returned. `Result` has the kind of error and a message.

Without BeaconBox the requests fail with `NotLaunched` and the game plays on. `IsAvailable()` tells whether BeaconBox is there, and `OnDisconnected` when it is gone.

## Finding and joining a server

```cpp
FBeaconBoxServerQuery Query;
Query.bNotFull = true;
Query.bFriendsFirst = true;
BeaconBox->ListServers(Query, FBeaconBoxServersRead::CreateUObject(this, &UMyMenu::ShowServers));

BeaconBox->JoinServer(Player, Server.Connect(), Server.ServerId, Password, FBeaconBoxDone::CreateUObject(this, &UMyMenu::JoinDone));
```

If players run some of the servers, `Server.Operator` says *Official* or *Community*: show it, and offer `Query.Operator` as a filter.

`JoinServer` gets a ticket and travels to the server. `JoinDone` is called before the travel, or with the reason why there is none. What goes wrong later, such as a wrong password, comes from Unreal: listen to `GEngine->OnNetworkFailure()`.

## Friends who join

When the player presses **Join** in BeaconBox or accepts an invite, the game gets `OnJoinRequested`. The request can also be older than your menu, because it may have started the game. So ask for it once:

```cpp
BeaconBox->OnJoinRequested.AddDynamic(this, &UMyMenu::Join);

FBeaconBoxJoinRequest Request;
if (BeaconBox->TakeJoinRequest(Request))
{
	Join(Request);  // JoinServer with Request.Connect and Request.ServerId
}
```

Friends get the **Join** button in one of two ways:

- **On your dedicated servers:** tick **Let friends join players on your servers** under **Publishing Studio › Multiplayer**. No code.
- **Anywhere else:** tell BeaconBox yourself, and again when the number of players changes.

```cpp
BeaconBox->SetJoinable(TEXT("203.0.113.7:7777"), 3, 8, false);  // address, players, places, password
BeaconBox->SetJoinable(TEXT("203.0.113.7:7777"), 3, 8, false, true);  // a match is on: Join is greyed out
BeaconBox->ClearJoinable();
```

## Hosting a game for friends

With **Players can host in the game** on in the Studio, a player's game can be a listen server. Open the level with `?listen`, and `ABeaconBoxGameMode` does the rest: it makes the player joinable with the game's port, checks the tickets of those who join, and keeps the number of players up to date. The host is an admin.

```cpp
UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/Harbor"), true, TEXT("listen"));
```

`CreateSession` of the Online Subsystem in a player's game does the same.

- **Match in progress:** `UBeaconBoxServer::Get()->SetInMatch(true)` when a match starts, `false` when the server waits again. A session with `bAllowJoinInProgress` off does this by itself between `StartSession` and `EndSession`.
- **Ports:** friends need UDP to the game's port and the one after it. `UBeaconBoxSubsystem::OnHostUnreachable` tells the host that a friend got no answer: show which ports to forward.
- `bHostListenServer = false` on the game mode turns it off.
- **Without the internet:** `bAllowUnverifiedLan = true` on the game mode lets players from the local network, or from the same PC, in without a ticket (see [A LAN party without the internet](README.md#servers-run-by-players)). `JoinServer` travels without one by itself when the player's BeaconBox is offline. `UBeaconBoxServer::Get()->IsVerified(Controller)` is false for such players. They are never admins, and `ReportProgress` refuses them. A game mode with another parent passes the `Address` of `PreLoginAsync` to `CheckLogin`.

Without the game mode: `UBeaconBoxServer::StartListen`, or `HostGame` and `VerifyTicket` of the subsystem.

`ListFriends` and `InviteFriend` are for a friends list in your own menu.

## Lobbies (optional)

Players gather in a lobby before a match (see [Lobbies](README.md#lobbies-optional)). Your game draws the lobby; the subsystem keeps it up to date.

```cpp
BeaconBox->CreateLobby(6, EBeaconBoxLobbyPrivacy::Friends, { { TEXT("races"), TEXT("3") }, { TEXT("track"), TEXT("Cloudbreak") } });
BeaconBox->OnLobbyChanged.AddDynamic(this, &UMyLobby::Draw);  // the whole lobby, after every change
BeaconBox->SetMemberValues({ { TEXT("ready"), TEXT("1") } });
```

- `OnLobbyEntered` and `OnLobbyChanged` give an `FBeaconBoxLobby`; `GetLobby` returns it at any time and `IsLobbyOwner` says whether the player owns it. `OnLobbyMemberJoined`, `OnLobbyMemberLeft`, `OnLobbySettingsChanged`, `OnLobbyMemberChanged` and `OnLobbyOwnerChanged` say what changed. `OnLobbyLeft` gives the reason.
- A join request with a `LobbyId` (from **Join** on a friend in a lobby, or an accepted invite) goes to `JoinLobby` instead of `JoinServer`.
- The owner calls `SetLobbySettings` and `KickMember`. `ListLobbies` finds public lobbies by their settings.
- A lobby plays the `net_version` of its owner's build. `ListLobbies` shows only lobbies of the player's version, and `JoinLobby` on one of another version fails with a message to update the game. **Join** on a friend in a lobby updates the game first.

**The match.** On a dedicated server, the owner calls `StartLobbyMatch(Connect, ServerId, bJoinableInMatch)`. To host it themselves, the owner opens the level with `?listen` and then calls `HostLobbyMatch(GamePort, QueryPort, bJoinableInMatch)`; `ABeaconBoxGameMode` checks the tickets as usual and leaves the way in to the lobby. Every member gets `OnLobbyMatchStarted`: hand it to `JoinServer`. The owner of a hosted match gets none: their game is the server. BeaconBox may refuse the match, for example when the game does not allow listen servers in Publishing Studio: then `HostLobbyMatch` answers with an error, nobody was sent to the owner, and the owner's game should leave the level and go back to the lobby. `EndLobbyMatch` brings everyone back to the lobby.

**With the Online Subsystem**, a session with `bUseLobbiesIfAvailable` is a lobby:

| Call | In the lobby |
|---|---|
| `CreateSession` | Creates it. The advertised settings become its settings. `bShouldAdvertise` makes it public; with presence only, it is for friends; otherwise for the invited |
| `FindSessions` with `SEARCH_LOBBIES` | Finds public lobbies whose settings equal the query's |
| `JoinSession`, `DestroySession` | Joins and leaves |
| `UpdateSession` (owner) | Changes the settings; every member gets `OnSessionSettingsUpdated`, and `OnSessionParticipantJoined` and `Left` when members come and go |
| `StartSession`, `EndSession` (owner) | Starts the match in the owner's game, which listens already, and ends it |

Members still connect from `UBeaconBoxSubsystem::OnLobbyMatchStarted`. Name settings in capitals, as Unreal's own (`MAPNAME`): a packaged game may change the case of an `FName`.

## Cloud saves

```cpp
BeaconBox->CloudWrite(TEXT("slots/1.sav"), Bytes);

BeaconBox->CloudRead(TEXT("slots/1.sav"), FBeaconBoxCloudRead::CreateWeakLambda(this, [this](const FBeaconBoxResult& Result, const TArray<uint8>& Bytes)
{
	if (Result.IsOk())
	{
		LoadProgress(Bytes);
	}
	else if (Result.Error == EBeaconBoxError::NotFound)
	{
		StartNew();
	}
}));
```

Treat any other failure as "unknown" and don't overwrite the save with an empty one. For a `USaveGame`, use `UGameplayStatics::SaveGameToMemory` and `LoadGameFromMemory`.

When the game already writes files, you may not need this: see [Cloud saves](README.md#cloud-saves).

## Achievements, stats and leaderboards

```cpp
FBeaconBoxReport Report;
Report.Stats.Add(TEXT("wins"), 1);
Report.Scores.Add(TEXT("best-round"), 90);
Report.Unlock.Add(TEXT("first-win"));
BeaconBox->ReportProgress(Report);

BeaconBox->GetLeaderboard(TEXT("best-round"), EBeaconBoxLeaderboardRange::Friends, 0, FBeaconBoxPlacesRead::CreateUObject(this, &UMyMenu::ShowPlaces));
```

For a single item there are `UnlockAchievement`, `ReportStat` and `SubmitScore`. `GetProgress` reads what the player has. See [the rules](README.md#achievements-stats-and-leaderboards).

## The dedicated server

Give your game mode the parent `ABeaconBoxGameMode`:

```cpp
#include "BeaconBoxGameMode.h"

AMyGameMode::AMyGameMode()
{
	ServerInfo.Name = TEXT("EU #1");
	ServerInfo.Region = TEXT("eu-north");
	ServerInfo.Mode = TEXT("Rush");
	ServerInfo.MaxPlayers = 8;
	ServerInfo.NetVersion = TEXT("1");
}
```

Override `PrepareServerInfo` to change these when the server starts, for example from the command line.

Create a key under **Publishing Studio › Multiplayer** and put it in the environment variable `BEACONBOX_SERVER_KEY`. Not on the command line, because Unreal writes that to its log.

The game mode then does the rest:

- It registers the server when the level starts, with the port Unreal listens on. The next port answers pings. Both are UDP and must be reachable for players.
- It lets in only players with a good ticket, and checks the password and the number of players.
- It gives players their names from BeaconBox, and removes those who are banned.

`UBeaconBoxServer` has what your game may add:

```cpp
#include "BeaconBoxServer.h"

UBeaconBoxServer* Server = UBeaconBoxServer::Get();
FBeaconBoxPlayer Player;
if (Server->FindPlayer(Controller, Player))
{
	Server->ReportProgress(Player.UserId, Report);
}

FBeaconBoxServerInfo Info = Server->GetInfo();
Info.Map = TEXT("Foundry");
Server->Update(Info);
```

`OnRegistered`, `OnOutOfReach`, `OnRefused` and `OnClosed` tell how the server stands with BeaconBox. `OnPlayerReported` is the answer to `ReportProgress`.

**Admins** come from `-Admins=id1,id2` on the command line, or `BEACONBOX_SERVER_ADMINS`. `Server->IsAdmin(Controller)` says whether a player may manage the server; the host of a listen server always may. `AddAdmin` adds one.

**Without a key**, if **Friends can join players on unregistered servers** is on: set `bRunWithoutKey` on the game mode, and give the server your game's ID with `-GameId=` or in `DefaultEngine.ini`:

```ini
[OnlineSubsystemBeaconBox]
GameId=01J...
```

Without `BEACONBOX_SERVER_KEY` the server then starts outside the list (`StartUnlisted`). `OnReady` follows once it has BeaconBox's public keys. It can't report progress. Players connect to its address, and their games call `SetJoinable`, so that friends can follow them.

If your game mode needs another parent, call the functions of `UBeaconBoxServer` yourself. Their comments say where.

### Building the server

The engine from the Epic Games Launcher can't build a server. Get Unreal Engine's source code from [its GitHub repository](https://github.com/UnrealEngine/UnrealEngine), check out the release tag of your engine version, and run `Setup.bat`. You don't need to build the whole editor: the command below builds only what the server needs.

Add a server target beside your game's target, in `Source/<Project>Server.Target.cs`:

```csharp
using UnrealBuildTool;

public class MyGameServerTarget : TargetRules
{
	public MyGameServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("MyGame");
	}
}
```

Then build, cook and package it with the source engine:

```
Engine\Build\BatchFiles\RunUAT.bat BuildCookRun -project=<path>\MyGame.uproject -server -noclient -serverplatform=Win64 -serverconfig=Development -build -cook -stage -pak -archive -archivedirectory=<output folder>
```

The first build takes hours, because it also builds the editor that cooks the content. The server is `WindowsServer\<Project>Server.exe` in the output folder. For a Linux server, install Epic's cross-compile toolchain for your engine version and use `-serverplatform=Linux`. Use `-serverconfig=Shipping` for the servers you run for players.

**Build the game with the same engine.** Unreal puts the engine's changelist in its network version and turns away players whose version differs. An engine built from source reports changelist 0, the Launcher's engine its own number. If players use a game built with another engine, start the server with `-networkversionoverride=<changelist>`, the `Changelist` in that engine's `Engine/Build/Build.version`.

**Building a server:** Unreal Engine from the Epic Games Launcher cannot build dedicated servers; you need the engine's source code for that. To test with the Launcher's version, start the editor as a server:

```
UnrealEditor.exe <path>\MyGame.uproject /Game/Maps/Harbor -server -log
```

## The Online Subsystem

In `DefaultEngine.ini`:

```ini
[OnlineSubsystem]
DefaultPlatformService=BeaconBox
```

| Interface | |
|---|---|
| Identity | The player is logged in from the start. `GetAuthToken` is a ticket |
| Friends, Presence | The friends list and the status text |
| Sessions | `FindSessions` is the server list. `CreateSession` registers a dedicated server, or hosts a listen server in a player's game. LAN sessions (`bIsLANMatch`, `bIsLanQuery`) go to Unreal's own LAN helper and never reach BeaconBox |
| External UI | Opens the friends list of BeaconBox, to invite |
| Achievements, Stats, Leaderboards, User Cloud | As described above |

Settings of a session that Unreal has no name for are in `OnlineSubsystemBeaconBox.h`, such as the region and the password.

Online Services, Unreal's newer interfaces, can run on top of this with Unreal's plugin *Online Services OSS Adapter*. We have not tested that.

## Testing without BeaconBox

Set the environment variable `BEACONBOX_SDK_MOCK` to `1` before you start the editor. The game then gets made-up answers. See [Without BeaconBox](README.md#without-beaconbox).

Servers have no such mode. Set `bAllowWithoutTicket` in your game mode to let players in while the server is not registered, and never ship it that way. **Play** in the editor always lets them in.
