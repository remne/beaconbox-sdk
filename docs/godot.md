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

The session uses Godot's own networking (ENet), so `@rpc`, `MultiplayerSpawner` and `MultiplayerSynchronizer` work as always.

## Friends who join

`join_requested` also arrives when the player presses **Join** on a friend or accepts an invite. Connect it as above and nothing else is needed to follow them.

Friends get that button in one of two ways:

- **On your dedicated servers:** tick **Let friends join players on your servers** under **Publishing Studio › Multiplayer**. No code.
- **Anywhere else:** tell BeaconBox yourself, and again when the number of players changes.

```gdscript
BeaconBox.set_joinable("203.0.113.7:7777", 3, 8, false)  # address, players, places, password
BeaconBox.clear_joinable()
```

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
