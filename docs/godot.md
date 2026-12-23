# BeaconBox in Godot

Needs Godot 4.7 or later. Players need Windows; dedicated servers run on Windows and Linux (x64).

## Install

1. Copy `godot/addons/beaconbox` into your project's `addons` folder.
2. Turn **BeaconBox** on under **Project › Project Settings › Plugins**. It adds two autoloads: `BeaconBox` and `BeaconBoxSession`.

## The player

```gdscript
func _ready() -> void:
	BeaconBox.logged_in.connect(func(user): $Name.text = user.gamer_tag)
	BeaconBox.join_requested.connect(BeaconBoxSession.join)
	BeaconBox.set_rich_presence("In the menu")
```

`BeaconBox` connects by itself when BeaconBox started the game. Started any other way, the game runs without it: requests return 0. In a run from the editor, the answers are made up.

## Finding and joining a server

```gdscript
BeaconBox.servers_listed.connect(func(_request, servers, _total): show_list(servers))
BeaconBox.list_servers({"not_full": true, "friends_first": true})

BeaconBoxSession.joined.connect(start_playing)
BeaconBoxSession.join_failed.connect(show_message)
BeaconBoxSession.join("%s:%d" % [server.address, server.game_port], server.server_id, password)
```

If players run some of the servers, each has `operator` (`"official"` or `"community"`): show it, and offer `{"operator": "official"}` as a filter.

The session uses Godot's own networking (ENet), so `@rpc`, `MultiplayerSpawner` and `MultiplayerSynchronizer` work as always.

## Friends who join

`join_requested` also arrives when the player presses **Join** on a friend or accepts an invite. Connect it as above and nothing else is needed to follow them.

Friends get that button in one of two ways:

- **On your dedicated servers:** tick **Let friends join players on your servers** under **Publishing Studio › Multiplayer**. No code.
- **Anywhere else:** tell BeaconBox yourself, and again when the number of players changes.

```gdscript
BeaconBox.set_joinable("203.0.113.7:7777", 3, 8, false)  # address, players, places, password
BeaconBox.set_joinable("203.0.113.7:7777", 3, 8, false, true)  # a match is on: Join is greyed out
BeaconBox.clear_joinable()
```

## Hosting a game for friends

With **Players can host in the game** on in the Studio, a player's game can be the server while they play:

```gdscript
var problem := BeaconBoxSession.host_for_friends(7777, 7, "", {"map": "Harbor", "mode": "Rush"})
BeaconBoxSession.player_joined.connect(func(peer_id, user_id, gamer_tag): spawn(peer_id))
BeaconBox.host_unreachable.connect(func(): show_port_help())  # forward UDP 7777 and 7778
```

The second number is how many others may join. The session tells BeaconBox how many play, and checks every ticket twice: with the public keys, and with the host's BeaconBox. `BeaconBoxSession.set_in_match(true)` greys out **Join** during a match. `BeaconBoxSession.leave()` stops hosting.

Without the session, call `BeaconBox.host_game(game_port, query_port, players, places, password, in_match)` and `BeaconBox.verify_ticket(ticket)`, which `ticket_verified` answers.

## Games on the same network

Godot has no LAN discovery, and the SDK adds none: like any Godot game, broadcast with `PacketPeerUDP` (`set_broadcast_enabled(true)`) and listen for the answers. Friends on the same network who join a host through BeaconBox reach it at its address there by themselves.

Without the internet, nobody gets a ticket. To play anyway, set `BeaconBoxSession.allow_unverified_lan = true` in the games on both sides (see [A LAN party without the internet](README.md#servers-run-by-players)). A player's `join` then connects without a ticket when their BeaconBox is offline. The server lets them in if they come from the local network or from the same PC, and `BeaconBoxSession.is_verified(peer_id)` is false for them. They are never admins, and `report_player_progress` refuses them. Without the session, call `BeaconBox.allow_unverified_lan(true)` on the server, and `BeaconBox.player_joined_unverified(user_id, gamer_tag, ip)` for a player without a ticket. It returns an empty text when they may come in, and the reason otherwise.

## Lobbies (optional)

Players gather in a lobby before a match (see [Lobbies](README.md#lobbies-optional)). Your game draws the lobby; the node keeps it up to date.

```gdscript
BeaconBox.create_lobby(8, "friends", {"mode": "Team Rush", "map": "Harbor"})
BeaconBox.lobby_changed.connect(func(lobby): draw_lobby(lobby))  # after every change
BeaconBox.set_member_values({"team": "red", "ready": "1"})
BeaconBox.lobby_join_requested.connect(func(lobby_id): BeaconBox.join_lobby(lobby_id))
```

- `lobby_entered` and `lobby_changed` give the whole lobby: `lobby_id`, `owner_id`, `privacy`, `max_members`, `settings`, `members` (each with `user_id`, `gamer_tag`, `values`) and `in_match`. `get_lobby()` returns it at any time, or an empty dictionary.
- `lobby_member_joined`, `lobby_member_left`, `lobby_settings_changed`, `lobby_member_values_changed` and `lobby_owner_changed` say what changed. `lobby_left` says why the player is out: `left`, `kicked`, `idle` or `gone`.
- The owner calls `set_lobby_settings(settings, privacy, max_members)` (an empty privacy and 0 keep those), and `kick_member(user_id)`.
- `list_lobbies({"mode": "Rush"}, true, 0)` finds public lobbies with these settings and a free place; `lobbies_listed` answers. `join_lobby(lobby_id)` joins one, `leave_lobby()` leaves.
- A lobby plays the `net_version` of its owner's build. The list shows only lobbies of the player's version, and joining one of another version fails with a message to update the game. **Join** on a friend in a lobby updates the game first.
- Settings and values are text: numbers and booleans you pass become text.

**The match.** On a dedicated server, the owner calls `start_lobby_match("203.0.113.7:7777", server_id, false)`. To host it in their own game, the owner calls `BeaconBoxSession.host_lobby_match(7777, 7)`, which hosts as in *Hosting a game for friends*. Every member then gets `lobby_match_started`; hand it to the session:

```gdscript
BeaconBox.lobby_match_started.connect(func(connect, server_id): BeaconBoxSession.join(connect, server_id))
BeaconBox.lobby_match_ended.connect(func(): show_lobby())
```

The owner of a hosted match gets no `lobby_match_started`: their game is the server. BeaconBox may refuse the match, for example when the game does not allow listen servers in Publishing Studio. Then hosting stops, nobody is sent to the owner, and `BeaconBoxSession.lobby_match_failed` says why; take the owner back to the lobby. A refused `start_lobby_match` ends in `request_failed`. After the match, the owner calls `end_lobby_match()`, and everyone is back in the lobby.

## Cloud saves

```gdscript
BeaconBox.cloud_write("slots/1.json", JSON.stringify(progress).to_utf8_buffer())

var request := BeaconBox.cloud_read("slots/1.json")
BeaconBox.cloud_file_read.connect(func(id, data): if id == request: load_progress(data))
BeaconBox.request_failed.connect(func(id, code, _message): if id == request and code == 10: start_new())
```

Code 10 means that there is no such file. Treat any other failure as "unknown" and don't overwrite the save with an empty one. `cloud_list` answers with `cloud_files_listed`, and `cloud_delete` with `request_done`.

When the game already writes files, you may not need this: see [Cloud saves](README.md#cloud-saves).

## Achievements, stats and leaderboards

```gdscript
BeaconBox.unlock_achievement("first-win")
BeaconBox.report_progress({
	"stats": [{"stat": "wins", "value": 1}],
	"scores": [{"leaderboard": "best-round", "score": 90}],
})
BeaconBox.progress_reported.connect(func(_id, result): print(result.unlocked, result.refused))

BeaconBox.get_leaderboard("best-round", "friends", 0)
BeaconBox.leaderboard_loaded.connect(func(_id, places, _total, mine): show_places(places, mine))
```

BeaconBox shows the player a message when an achievement unlocks, so the game doesn't have to. See [the rules](README.md#achievements-stats-and-leaderboards).

## The dedicated server

Export the same project for Windows or Linux and start it with `--headless`. Create a key under **Publishing Studio › Multiplayer** and put it in the environment variable `BEACONBOX_SERVER_KEY`.

```gdscript
var problem := BeaconBoxSession.host({
	"name": "EU #1", "region": "eu-north", "game_port": 7777, "query_port": 7778,
	"map": "Harbor", "mode": "Rush", "max_players": 8, "net_version": "1",
})
BeaconBoxSession.player_joined.connect(func(peer_id, user_id, gamer_tag): spawn(peer_id))
```

A player counts as connected only after the ticket was checked. A peer without a good ticket never triggers `peer_connected`.

To report for a player, call `BeaconBox.report_player_progress(user_id, report)` with the same dictionary as `report_progress`. `player_progress_reported` or `player_progress_failed` follows.

Both ports are UDP and must be reachable for players. Call `BeaconBox.update_server({"map": "Foundry"})` when something changes.

To try networking without BeaconBox, use `BeaconBoxSession.host_unverified(7777, 8)`. Only your own machine can reach such a server.

**Without a key**, if **Friends can join players on unregistered servers** is on: `BeaconBoxSession.host_unlisted(registration, game_id)` with your game's ID from the Studio. `server_ready` follows once the server has BeaconBox's public keys. The server is not in the list, and can't report progress. The players' games call `set_joinable`, so that friends can follow them.

**Admins** come from `--admins=id1,id2` after `--` on the command line, or `BEACONBOX_SERVER_ADMINS`. `BeaconBoxSession.is_admin(peer_id)` says whether a player may manage the server; the host of `host_for_friends` always may. `BeaconBox.add_admin(user_id)` adds one.
