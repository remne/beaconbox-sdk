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
BeaconBox->ClearJoinable();
```

`ListFriends` and `InviteFriend` are for a friends list in your own menu.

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

If your game mode needs another parent, call the functions of `UBeaconBoxServer` yourself. Their comments say where.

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
| Sessions | `FindSessions` is the server list. `CreateSession` works on dedicated servers only |
| External UI | Opens the friends list of BeaconBox, to invite |
| Achievements, Stats, Leaderboards, User Cloud | As described above |

Settings of a session that Unreal has no name for are in `OnlineSubsystemBeaconBox.h`, such as the region and the password.

Online Services, Unreal's newer interfaces, can run on top of this with Unreal's plugin *Online Services OSS Adapter*. We have not tested that.

## Testing without BeaconBox

Set the environment variable `BEACONBOX_SDK_MOCK` to `1` before you start the editor. The game then gets made-up answers. See [Without BeaconBox](README.md#without-beaconbox).

Servers have no such mode. Set `bAllowWithoutTicket` in your game mode to let players in while the server is not registered, and never ship it that way. **Play** in the editor always lets them in.
