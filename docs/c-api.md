# The C interface

For engines without a BeaconBox plugin, and for your own engine in C, C++ or any language that can call C. The functions are documented in the header, [beaconbox_sdk.h](../c/include/beaconbox_sdk.h).

The libraries are in `c`. On Windows, link with `beaconbox_sdk.dll.lib` or load the DLL yourself. Ship `beaconbox_sdk.dll` (or `libbeaconbox_sdk.so` for a Linux server) next to your program, together with `THIRD-PARTY-NOTICES.txt`.

## In the game

```c
#include "beaconbox_sdk.h"

static void on_event(const BbEvent *event, void *user_data) {
    if (event->error != 0) {
        log_line(event->message);
    } else if (event->kind == BB_EVENT_KIND_JOIN_REQUESTED) {
        connect_to(json_string(event->json, "connect"));
    }
}

// At startup:
int32_t error = bb_init(BB_ABI_VERSION);
if (error == 0) {
    bb_set_callback(on_event, NULL);
    bb_get_user();
} // Otherwise play on without BeaconBox.

// Once per frame:
bb_run_callbacks();
```

Set `BEACONBOX_SDK_MOCK=1` to get made-up answers while you develop without the BeaconBox client.

### Results

| Request | JSON of the completed event |
|---|---|
| `bb_get_user` | `user_id`, `gamer_tag`, `avatar_url` |
| `bb_get_ticket` | `ticket`, `expires_at` |
| `bb_list_servers` | `total`, and up to 50 `servers` with `server_id`, `name`, `region`, `address`, `game_port`, `map`, `mode`, `tags`, `players`, `max_players`, `password_protected`, `ping_ms`, `friends`, `favorite`, `operator` (`official`, `community`) |
| `bb_list_friends` | `friends` with `user_id`, `gamer_tag`, `status`, `rich` |
| `bb_cloud_list` | `files` with `path`, `size`, `modified_at` (seconds since 1970) |
| the others | `{}` |

### Cloud saves

`bb_cloud_write`, `bb_cloud_read`, `bb_cloud_delete` and `bb_cloud_list` work on files that follow the player to another PC. After `bb_cloud_read`, the contents are in the event's `data` and `data_size`, not in its JSON. `BB_ERROR_NOT_FOUND` means that there is no such file. Treat any other failure as "unknown" and don't overwrite the save with an empty one.

When the game already writes files, you may not need this: see [Cloud saves](README.md#cloud-saves).

### Achievements, stats and leaderboards

`bb_unlock_achievement`, `bb_report_stat` and `bb_submit_score` report one thing. `bb_report_progress` takes several, up to 100 of each kind:

```c
bb_report_progress("{\"unlock\":[\"first-win\"],"
    "\"stats\":[{\"stat\":\"wins\",\"value\":1}],"
    "\"scores\":[{\"leaderboard\":\"best-round\",\"score\":90}]}");
```

The answer has `queued` (BeaconBox gets it later), `unlocked`, `stats` and `refused`. `bb_get_progress` reads what the player reached, and `bb_get_leaderboard` 50 places at a time. See [the rules](README.md#achievements-stats-and-leaderboards).

### Server list queries

All keys are optional: `region`, `mode`, `map`, `tags`, `tag_match` (`all`, `any`), `name`, `not_full`, `not_empty`, `no_password`, `net_version` (the installed build's when absent), `operator` (`official`, `community`), `sort` (`ping`, `players`, `name`), `friends_first`, `page` (from 0), `refresh`.

### Lobbies

Optional (see [Lobbies](README.md#lobbies-optional)). `bb_create_lobby`, `bb_join_lobby`, `bb_leave_lobby`, `bb_set_lobby_settings`, `bb_set_member_values`, `bb_kick_member`, `bb_list_lobbies`, `bb_start_lobby_match` and `bb_end_lobby_match` complete with the lobby as JSON (`bb_list_lobbies` with `lobbies` and `total`):

```c
bb_create_lobby("{\"max_members\":8,\"privacy\":\"friends\",\"settings\":{\"mode\":\"Rush\"}}");
bb_set_member_values("{\"team\":\"red\"}");
bb_start_lobby_match("{\"server\":{\"kind\":\"host\",\"port\":7777,\"query_port\":7778}}");
```

The events `BB_EVENT_KIND_LOBBY_ENTERED` and `BB_EVENT_KIND_LOBBY_CHANGED` carry the whole lobby; the others (`MEMBER_JOINED`, `MEMBER_LEFT`, `SETTINGS_CHANGED`, `MEMBER_VALUES_CHANGED`, `OWNER_CHANGED`, `MATCH_STARTED`, `MATCH_ENDED`, `LEFT`) say what changed. `bb_get_lobby` returns the current lobby, or `NULL`. A `BB_EVENT_KIND_JOIN_REQUESTED` with a `lobby_id` and no `connect` asks the game to join that lobby. The owner of a match their own game hosts gets no `MATCH_STARTED`. The keys of `settings` and `values` stay as you wrote them.

## In the dedicated server

A server needs a key from **Publishing Studio › Multiplayer**. Give it to the server in the environment variable `BEACONBOX_SERVER_KEY`, never in a file you ship.

```c
int32_t error = bb_server_start(BB_ABI_VERSION, NULL,
    "{\"name\":\"EU #1\",\"region\":\"eu-north\",\"game_port\":7777,\"query_port\":7778,"
    "\"map\":\"Harbor\",\"mode\":\"Rush\",\"max_players\":8,\"net_version\":\"1\"}");
```

1. The player's game calls `bb_get_ticket` and sends the ticket to your server.
2. Your server calls `bb_server_player_joined(ticket)`.
3. Let the player in only after `BB_EVENT_KIND_TICKET_CHECKED` with that number and error 0. It says who they are.
4. On `BB_EVENT_KIND_PLAYER_REFUSED`, disconnect the player: the account may be banned.
5. Call `bb_server_player_left(user_id)` when they leave.

`bb_server_report_progress(user_id, report_json)` reports for a player, with the same JSON as `bb_report_progress`. A server may also write what is *written by servers only*. `BB_EVENT_KIND_PLAYER_PROGRESS_REPORTED` follows; while BeaconBox is out of reach, the SDK keeps trying.

The query port (UDP) must be reachable, or players see no ping. If BeaconBox is out of reach, the server plays on and registers again by itself.

## Servers run by players

See [Servers run by players](README.md#servers-run-by-players) for when each is allowed.

**A game that hosts** (a listen server) runs `bb_server_start_unlisted` for pings and ticket checks, then makes the player joinable:

```c
bb_server_start_unlisted(BB_ABI_VERSION, game_id, registration_json);
bb_server_add_admin(my_user_id);  // the host manages their own game
bb_host_game(7777, 7778, 1, 8, false, false);  // ports, players, places, password, in match
```

Call `bb_host_game` again when the number of players changes or a match starts, and `bb_clear_joinable` to stop. For each player who joins, check the ticket with `bb_server_player_joined` and also with `bb_verify_ticket`, which knows about bans: its event has `user_id`, `gamer_tag` and `suspended`. `BB_EVENT_KIND_HOST_UNREACHABLE` says that a friend got no answer on the query port.

**A server without a key** is the same `bb_server_start_unlisted` on its own. `BB_EVENT_KIND_SERVER_READY` follows once it has BeaconBox's public keys; tickets are checked after that. The players' games call `bb_set_joinable` with the server's address.

`bb_server_is_admin(user_id)` is true for an admin whose ticket was good. Admins also come from `BEACONBOX_SERVER_ADMINS`.

**Without the internet** (see [A LAN party without the internet](README.md#servers-run-by-players)): `bb_server_allow_unverified_lan(true)` lets players without a ticket in. When `bb_get_ticket` fails with `BB_ERROR_OFFLINE`, the player's game sends the server the `user_id` and `gamer_tag` of `bb_get_user` instead. The server calls `bb_server_player_joined_unverified(user_id, gamer_tag, ip)` with the IP the player connected from. On 0 the player is in, unverified. Otherwise it returns `BB_ERROR_REFUSED`, and `bb_last_error` says why: not allowed, not from the local network or this PC, not a gamer tag, or already in with a ticket. `bb_server_is_verified(user_id)` tells the two kinds apart. Unverified players are never admins, and `bb_server_report_progress` refuses them. Call `bb_server_player_left` when they leave, as for anyone.

`bb_set_joinable` takes `in_match` last since ABI 2: while it is true, friends see *Match in progress*.
