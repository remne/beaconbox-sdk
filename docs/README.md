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

**Match in progress:** a server that takes nobody during a match sets `in_match` with `set_joinable` (or `host_game`) when the match starts, and clears it when it waits for players again. Friends then see **Join** greyed out with *Match in progress*, and BeaconBox never sends anyone into a match.

## Servers run by players

Besides your own servers, players can run servers. Game traffic still goes straight between the players and the server: there is no relay. Each kind is off until you allow it under **Publishing Studio › Multiplayer**.

| | Who runs it | Signs in with | In the server list | Reports progress |
|---|---|---|---|---|
| **Your server** | Your team | A server key | Yes, marked *Official* | Yes |
| **Community server** | A player who has the game | The player's own server key | Yes, marked *Community* | No |
| **Hosted by a player** | A player, in the game, while playing | The player's BeaconBox | No | No |
| **Without a key** | Anyone | Nothing | No | No |

- **Hosted by a player** (*Players can host in the game*): the game is a listen server. `host_game` with its ports makes the player joinable, at the address BeaconBox sees them at. Only those allowed to join the player see it. Tickets are checked with BeaconBox's public keys, and again by the host's BeaconBox, which knows about bans.
- **Community server** (*Players can run listed servers*): a player creates a server key on the game's page, under **Host a server**, and gives it to the server as `BEACONBOX_SERVER_KEY`, as you do. The server registers like yours, counts against the same limit, and the player is its admin. Your team and BeaconBox staff can revoke such keys, and stop a player from hosting the game, under **Multiplayer**. The list has a filter for *Official* and *Community* servers (`operator` in the query, and on each server).
- **Without a key** (*Friends can join players on unregistered servers*): a dedicated server that anyone may run. It checks tickets with BeaconBox's public keys, which needs no key. Players connect to its address, and their games call `set_joinable`, so their friends can follow. While the setting is off, BeaconBox ignores `set_joinable` with the address of a server it doesn't list: friends see the player in the game, but get no **Join**. Your own registered servers need no setting.

None of these can write anything written by servers only: only your own servers are trusted with that.

**Reaching a host.** The game's port and the query port after it are UDP and must be reachable from the internet. Behind a router the host forwards both to their PC. When a friend's game gets no answer on the query port, the join fails with *The host can't be reached*, and the host's game gets a *host unreachable* event: tell the player which ports to forward.

**Games on the same network.** Finding games on the local network is your engine's job, as in any game: Unreal's LAN sessions, or a broadcast with `PacketPeerUDP` in Godot. The SDK adds nothing to it, and LAN games never reach BeaconBox. When a friend joins a player who hosts from the same network, BeaconBox gives them the host's address there too, and their game tries it first: they need no forwarded ports. Players on the network still need BeaconBox to get a ticket.

**A LAN party without the internet.** A ticket proves who a player is, that they own the game and that they aren't banned, and only BeaconBox's servers can issue one. Offline, the BeaconBox client still knows who is signed in, but it can't get a ticket. A game can let such players in anyway; it is off by default. When it is on, a server lets a player in without a ticket if they connect from the local network or from the same PC. Their games send the user ID and gamer tag that their BeaconBox client knows. Nothing proves that these are true, so such players are *unverified*: they are never admins, and the server can't report progress for them. Their own progress waits in their BeaconBox client until it is online again. Turn it on only if players can't win anything on the server that matters. In Godot that is `BeaconBoxSession.allow_unverified_lan`, in Unreal `bAllowUnverifiedLan` on `ABeaconBoxGameMode`, and in C `bb_server_allow_unverified_lan`.

**Admins.** A server lists who may manage it by BeaconBox user ID: `-Admins=id1,id2` in Unreal, `--admins=id1,id2` in Godot, or the environment variable `BEACONBOX_SERVER_ADMINS`. A player who hosts is one. `is_admin` is true for a listed player once their ticket was good. What admins may do, such as kicking or changing the map, is up to your game. Players copy their user ID from their profile in BeaconBox.

## Lobbies (optional)

A lobby is a group that gathers in the running game before a match: a team-up for a shooter, the grid of a race series. Your game draws the lobby screen; BeaconBox keeps who is in it and its data, and tells every member when something changes. No game traffic goes through a lobby. A game without lobbies needs none of this: joining a server and joining a friend work without them.

- **Create or join.** A player creates a lobby with its number of places, who may join, and its first settings. They join one from a list of public lobbies, by pressing **Join** on a friend who is in one, or by accepting an invite to it. Being in a lobby makes the player joinable: friends see **Join**, and the game gets a *join requested* event with the lobby instead of an address. A player is in one lobby at a time; creating or joining another leaves the first.
- **Who may join:** *friends* (the owner's friends and whoever is invited), *invited* (only those the members invite), or *public* (anyone, also through the list).
- **Settings and values.** The owner's *settings* describe the match, such as the mode and the map. Each member has their own *values*, such as a team or *ready*. Both are text keys and text values that only your game understands. By default a lobby has at most 64 places, 32 keys of 32 characters each, and values of 256 characters.
- **Events.** Every member hears that someone joined or left, that settings or values changed, that the owner changed, and, after each change, the whole lobby as it is now. Use the whole lobby to draw the screen, and the single events for sounds and messages.
- **The owner** changes the settings, removes members and starts the match. When the owner leaves, the member who joined next owns the lobby.
- **The match.** The owner starts it on a dedicated server, with its address, or on their own game, which hosts it as a listen server (see *Servers run by players*). Every member gets *match started* with the address to connect to; a host's address is checked the same way as for **Join**, first on the local network. When the match ends, the owner ends it in the lobby too and everyone is back, ready for the next one.
- **Leaving.** A player leaves by a call, when they join another lobby, when the owner removes them, when their game ends, or when they go offline. A lobby where nothing happens for two hours closes.

Test it with `BEACONBOX_SDK_MOCK=1`: the made-up friend Ada has a public lobby with the setting `mode` = `Rush`, which the list finds and the game can join.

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

With `BEACONBOX_SDK_MOCK=1`, a server without a key and a game that hosts ask BeaconBox for nothing either: they let in the made-up player, whose ticket is `mock`. So you can try hosting with two copies of the game on one PC.
