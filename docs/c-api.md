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
| `bb_list_servers` | `total`, and up to 50 `servers` with `server_id`, `name`, `region`, `address`, `game_port`, `map`, `mode`, `tags`, `players`, `max_players`, `password_protected`, `ping_ms`, `friends`, `favorite` |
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

All keys are optional: `region`, `mode`, `map`, `tags`, `tag_match` (`all`, `any`), `name`, `not_full`, `not_empty`, `no_password`, `net_version` (the installed build's when absent), `sort` (`ping`, `players`, `name`), `friends_first`, `page` (from 0), `refresh`.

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
