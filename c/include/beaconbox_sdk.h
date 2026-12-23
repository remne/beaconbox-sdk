// The BeaconBox game SDK. Generated; do not edit.
//
// Text is UTF-8 and ends with a zero byte. Data travels as JSON objects with
// snake_case keys; ignore keys you do not know, newer versions add some.
//
// Every call returns at once. Results and events arrive in your callback,
// and only while you are inside bb_run_callbacks, on the thread that called
// it. All functions may be called from any thread, also from the callback.
//
// docs/c-api.md describes the requests, events and their JSON.


#ifndef BEACONBOX_SDK_H
#define BEACONBOX_SDK_H

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

// The version of this interface. Pass it to `bb_init` and
// `bb_server_start`, so a library that is too old or too new says so.
#define BB_ABI_VERSION 2

// What an event is about.
enum BbEventKind
#if defined(__cplusplus) || __STDC_VERSION__ >= 202311L
  : int32_t
#endif // defined(__cplusplus) || __STDC_VERSION__ >= 202311L
 {
  // The client accepted the game. JSON: `client_version`, `game_id`,
  // `user_id`.
  BB_EVENT_KIND_CONNECTED = 1,
  // The client is gone; every later request fails.
  BB_EVENT_KIND_DISCONNECTED = 2,
  // A request was answered. The JSON depends on the request.
  BB_EVENT_KIND_COMPLETED = 3,
  // The player chose a server in the client while the game runs. JSON:
  // `connect`, `server_id`; or `lobby_id`, and an empty `connect`, to
  // join a friend's lobby with `bb_join_lobby`.
  BB_EVENT_KIND_JOIN_REQUESTED = 4,
  // A friend could not reach the game this player hosts: its ports are
  // likely closed. JSON: `{}`.
  BB_EVENT_KIND_HOST_UNREACHABLE = 5,
  // The player is in a lobby now: they created or joined it. JSON: the
  // lobby (`lobby_id`, `owner_id`, `privacy`, `max_members`, `settings`,
  // `members`, `in_match`, `revision`, ...).
  BB_EVENT_KIND_LOBBY_ENTERED = 6,
  // Someone joined the lobby. JSON: the member (`user_id`, `gamer_tag`,
  // `values`).
  BB_EVENT_KIND_LOBBY_MEMBER_JOINED = 7,
  // Someone left the lobby or was kicked. JSON: `user_id`.
  BB_EVENT_KIND_LOBBY_MEMBER_LEFT = 8,
  // The owner changed the settings. JSON: `settings`, all of them.
  BB_EVENT_KIND_LOBBY_SETTINGS_CHANGED = 9,
  // A member changed their values. JSON: `user_id`, `values`.
  BB_EVENT_KIND_LOBBY_MEMBER_VALUES_CHANGED = 10,
  // Another member owns the lobby. JSON: `owner_id`.
  BB_EVENT_KIND_LOBBY_OWNER_CHANGED = 11,
  // The owner started the match: connect there now. JSON: `lobby_id`,
  // `connect`, and `server_id` for a registered server. The owner of a
  // match their own game hosts gets none.
  BB_EVENT_KIND_LOBBY_MATCH_STARTED = 12,
  // The match ended; the members are still in the lobby. JSON: `{}`.
  BB_EVENT_KIND_LOBBY_MATCH_ENDED = 13,
  // After the lobby events above: the whole lobby as it is now. JSON: as
  // for `BB_EVENT_KIND_LOBBY_ENTERED`.
  BB_EVENT_KIND_LOBBY_CHANGED = 14,
  // The player is no longer in the lobby. JSON: `lobby_id`, `reason`
  // (`left`, `kicked`, `idle` or `gone`).
  BB_EVENT_KIND_LOBBY_LEFT = 15,
  // The server is in the list. JSON: `server_id`, `address`.
  BB_EVENT_KIND_SERVER_REGISTERED = 101,
  // BeaconBox is out of reach; the SDK keeps trying.
  BB_EVENT_KIND_SERVER_DISCONNECTED = 102,
  // BeaconBox does not list the server. JSON: `reason`, `message`.
  BB_EVENT_KIND_SERVER_REFUSED = 103,
  // The answer to `bb_server_player_joined`. JSON of a good ticket:
  // `user_id`, `gamer_tag`. Otherwise `error` is a `BbTicketError`.
  BB_EVENT_KIND_TICKET_CHECKED = 104,
  // BeaconBox confirmed a player. JSON: `user_id`, `gamer_tag`.
  BB_EVENT_KIND_PLAYER_CONFIRMED = 105,
  // Disconnect this player. JSON: `user_id`, `reason`.
  BB_EVENT_KIND_PLAYER_REFUSED = 106,
  // The key was revoked or the game suspended; the server stops. JSON:
  // `reason`.
  BB_EVENT_KIND_SERVER_CLOSED = 107,
  // The answer to `bb_server_report_progress`. JSON: as for
  // `bb_report_progress`.
  BB_EVENT_KIND_PLAYER_PROGRESS_REPORTED = 108,
  // A server without a key has the keys to check tickets with. JSON: `{}`.
  BB_EVENT_KIND_SERVER_READY = 109,
};
#ifndef __cplusplus
#if __STDC_VERSION__ >= 202311L
typedef enum BbEventKind BbEventKind;
#else
typedef int32_t BbEventKind;
#endif // __STDC_VERSION__ >= 202311L
#endif // __cplusplus

// Why a call or request failed.
enum BbError
#if defined(__cplusplus) || __STDC_VERSION__ >= 202311L
  : int32_t
#endif // defined(__cplusplus) || __STDC_VERSION__ >= 202311L
 {
  // It did not.
  BB_ERROR_NONE = 0,
  // The game was not started by BeaconBox: play without its features.
  BB_ERROR_NOT_LAUNCHED = 1,
  // The client went away.
  BB_ERROR_DISCONNECTED = 2,
  // No answer in time.
  BB_ERROR_TIMEOUT = 3,
  // The client refused the connection or did not understand a message.
  BB_ERROR_PROTOCOL = 4,
  // The client is too old for this request.
  BB_ERROR_UNSUPPORTED = 5,
  // A value is missing, too long or malformed.
  BB_ERROR_INVALID_VALUE = 6,
  // Nobody is signed in to the client.
  BB_ERROR_NOT_SIGNED_IN = 7,
  // BeaconBox cannot be reached over the network.
  BB_ERROR_OFFLINE = 8,
  // BeaconBox refused; the message says why.
  BB_ERROR_REFUSED = 9,
  // What the request names does not exist.
  BB_ERROR_NOT_FOUND = 10,
  // A file on this PC cannot be read or written.
  BB_ERROR_STORAGE = 11,
  // The library does not support the requested `BB_ABI_VERSION`.
  BB_ERROR_WRONG_ABI = 100,
  // `bb_init` or `bb_server_start` was not called, or was called twice.
  BB_ERROR_WRONG_STATE = 101,
  // The server cannot start; the message says why.
  BB_ERROR_CANNOT_START = 102,
};
#ifndef __cplusplus
#if __STDC_VERSION__ >= 202311L
typedef enum BbError BbError;
#else
typedef int32_t BbError;
#endif // __STDC_VERSION__ >= 202311L
#endif // __cplusplus

// Why a ticket is not accepted.
enum BbTicketError
#if defined(__cplusplus) || __STDC_VERSION__ >= 202311L
  : int32_t
#endif // defined(__cplusplus) || __STDC_VERSION__ >= 202311L
 {
  // BeaconBox was not reached yet, or the server was closed.
  BB_TICKET_ERROR_NOT_READY = 1,
  // Not a ticket.
  BB_TICKET_ERROR_MALFORMED = 2,
  // Signed with a key BeaconBox does not know.
  BB_TICKET_ERROR_UNKNOWN_KEY = 3,
  // Not signed by BeaconBox.
  BB_TICKET_ERROR_BAD_SIGNATURE = 4,
  // Issued for another game.
  BB_TICKET_ERROR_WRONG_GAME = 5,
  // Issued for another server.
  BB_TICKET_ERROR_WRONG_SERVER = 6,
  // Too old.
  BB_TICKET_ERROR_EXPIRED = 7,
  // Shown before.
  BB_TICKET_ERROR_USED = 8,
};
#ifndef __cplusplus
#if __STDC_VERSION__ >= 202311L
typedef enum BbTicketError BbTicketError;
#else
typedef int32_t BbTicketError;
#endif // __STDC_VERSION__ >= 202311L
#endif // __cplusplus

// A result or event. The pointers are valid until the callback returns.
typedef struct BbEvent {
  // A `BbEventKind`. Ignore kinds you do not know.
  int32_t kind;
  // The request this answers, or 0.
  uint32_t request;
  // 0, or a `BbError` (a `BbTicketError` for tickets).
  int32_t error;
  // What went wrong, for logs; empty otherwise.
  const char *message;
  // A JSON object; `{}` when there is nothing to tell.
  const char *json;
  // The contents after `bb_cloud_read`, otherwise `NULL`. Not text: there
  // is no zero byte at the end.
  const uint8_t *data;
  // How many bytes `data` has.
  size_t data_size;
} BbEvent;

// Receives results and events inside `bb_run_callbacks`.
typedef void (*BbCallback)(const struct BbEvent *event, void *user_data);

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

// Connects to the BeaconBox client that started the game. Returns 0 or a
// `BbError`; `BB_ERROR_NOT_LAUNCHED` means: play on without BeaconBox.
// Requests may follow at once.
int32_t bb_init(uint32_t abi_version);

// Ends the connection to the client. Events that were not delivered yet
// are lost.
void bb_shutdown(void);

// Sets the function that receives results and events; `NULL` removes it.
// `user_data` is handed back with every event.
void bb_set_callback(BbCallback callback, void *user_data);

// Delivers what arrived since the last call. Call it once per frame.
void bb_run_callbacks(void);

// Why the last call on this thread failed. Valid until the next call on
// this thread.
const char *bb_last_error_message(void);

// Who plays. Completes with `user_id`, `gamer_tag`, `avatar_url`.
//
// This and the other requests return a number that the completed event
// repeats, or 0 when the call itself failed (`bb_last_error_message`).
uint32_t bb_get_user(void);

// Shows friends one line of status text, such as "Harbor, round 2".
//
// # Safety
// `status` is a C string.
uint32_t bb_set_rich_presence(const char *status);

// Removes the status text.
uint32_t bb_clear_rich_presence(void);

// Lets friends join the player's session: they get the **Join** button in
// BeaconBox, and their game a `BB_EVENT_KIND_JOIN_REQUESTED` event. Call it
// again when the number of players changes. A game whose multiplayer
// settings let friends follow players to its dedicated servers does not
// need it.
//
// # Safety
// `connect` is a C string: the address (`host:port`) your game connects to.
uint32_t bb_set_joinable(const char *connect,
                         uint32_t slots_used,
                         uint32_t slots_max,
                         bool requires_password,
                         bool in_match);

// The player hosts the game on this computer, and friends may join it.
// BeaconBox fills in the player's public address; the ports
// must be open to the internet. Call it again when the number of players
// changes, and `bb_clear_joinable` to stop. `in_match`: a match is running
// that no one can join now. Needs the game's setting "Players can host in
// the game".
uint32_t bb_host_game(uint16_t game_port,
                      uint16_t query_port,
                      uint32_t slots_used,
                      uint32_t slots_max,
                      bool requires_password,
                      bool in_match);

// Checks the ticket of a player who joins the game this player hosts.
// Completes with `user_id`, `gamer_tag`, `suspended`; a ticket that is not
// good fails the request.
//
// # Safety
// `ticket` is a C string.
uint32_t bb_verify_ticket(const char *ticket);

// Closes the session to friends.
uint32_t bb_clear_joinable(void);

// A ticket that proves to a game server who plays. Send it there at once:
// it is good for a few minutes and only once. `server_id` is from the
// server list, or `NULL` for a ticket that any server of the game accepts.
// Completes with `ticket`, `expires_at`.
//
// # Safety
// `server_id` is a C string or `NULL`.
uint32_t bb_get_ticket(const char *server_id);

// The game's servers. `query_json` holds filters and the order, or is
// `NULL` for all of them. Completes with `servers` and `total`.
//
// # Safety
// `query_json` is a C string or `NULL`.
uint32_t bb_list_servers(const char *query_json);

// The player's friends. Completes with `friends`.
uint32_t bb_list_friends(void);

// Invites a friend to this game.
//
// # Safety
// `user_id` is a C string.
uint32_t bb_invite_friend(const char *user_id);

// Creates a lobby and enters it, leaving any other. `request_json` holds
// `max_members` (2 or more), `privacy` (`friends`, `invited` or `public`)
// and the first `settings`, or is `NULL` for a lobby of friends. Completes
// with the lobby; `BB_EVENT_KIND_LOBBY_ENTERED` follows.
//
// # Safety
// `request_json` is a C string or `NULL`.
uint32_t bb_create_lobby(const char *request_json);

// Joins a lobby, leaving any other: one from `bb_list_lobbies`, or the
// `lobby_id` of `BB_EVENT_KIND_JOIN_REQUESTED`. Completes with the lobby;
// `BB_EVENT_KIND_LOBBY_ENTERED` follows.
//
// # Safety
// `lobby_id` is a C string.
uint32_t bb_join_lobby(const char *lobby_id);

// Leaves the lobby. `BB_EVENT_KIND_LOBBY_LEFT` follows.
uint32_t bb_leave_lobby(void);

// The owner replaces every setting of the lobby. `settings_json` holds
// `settings`, and may change `privacy` and `max_members`. Completes with
// the lobby.
//
// # Safety
// `settings_json` is a C string.
uint32_t bb_set_lobby_settings(const char *settings_json);

// Replaces the player's own values in the lobby, such as a team or
// *ready*. `values_json` is an object of texts. Completes with the lobby.
//
// # Safety
// `values_json` is a C string.
uint32_t bb_set_member_values(const char *values_json);

// The owner removes a member from the lobby.
//
// # Safety
// `user_id` is a C string.
uint32_t bb_kick_member(const char *user_id);

// The game's public lobbies, newest first. `search_json` holds the
// `settings` a lobby must have, `with_space` and `page`, or is `NULL` for
// the first page of all of them. Completes with `lobbies`, `total`,
// `per_page`.
//
// # Safety
// `search_json` is a C string or `NULL`.
uint32_t bb_list_lobbies(const char *search_json);

// The owner starts the match. `match_json` holds `server`: `{"kind":
// "server", "connect": "address:port", "server_id": ...}` for a dedicated
// server, or `{"kind": "host", "port": ..., "query_port": ...}` when the
// owner's game hosts it; and `joinable_in_match`. Every member gets
// `BB_EVENT_KIND_LOBBY_MATCH_STARTED`. Completes with the lobby.
//
// # Safety
// `match_json` is a C string.
uint32_t bb_start_lobby_match(const char *match_json);

// The owner ends the match; the members stay in the lobby. Completes with
// the lobby.
uint32_t bb_end_lobby_match(void);

// The lobby the player is in, as JSON like `BB_EVENT_KIND_LOBBY_CHANGED`,
// or `NULL` when they are in none. The text is good until the next call on
// this thread.
const char *bb_get_lobby(void);

// Unlocks an achievement. Completes like `bb_report_progress`.
//
// # Safety
// `api_name` is a C string.
uint32_t bb_unlock_achievement(const char *api_name);

// Reports a value of a stat, or what to add to one that counts up.
// Completes like `bb_report_progress`.
//
// # Safety
// `api_name` is a C string.
uint32_t bb_report_stat(const char *api_name, double value);

// Submits a score to a leaderboard. Completes like `bb_report_progress`.
//
// # Safety
// `leaderboard` is a C string.
uint32_t bb_submit_score(const char *leaderboard, int64_t score);

// Reports several things at once: `stats` (`stat`, `value`), `unlock`
// (names) and `scores` (`leaderboard`, `score`), up to 100 of each. Better
// than many single calls at the end of a round.
//
// Completes with `queued` (BeaconBox gets it later), `unlocked`, `stats`
// and `refused` (`api_name`, `reason`).
//
// # Safety
// `report_json` is a C string.
uint32_t bb_report_progress(const char *report_json);

// What the player reached. Completes with `achievements`, `stats` and
// `leaderboards`.
uint32_t bb_get_progress(void);

// Part of a leaderboard: `range` is `top`, `around_me` or `friends`, or
// `NULL` for the top; `page` counts from 0, 50 places each. Completes with
// `places`, `total` and `mine`.
//
// # Safety
// `leaderboard` is a C string, `range` one or `NULL`.
uint32_t bb_get_leaderboard(const char *leaderboard, const char *range, uint32_t page);

// Writes a file among the player's cloud saves, whole or not at all. `path`
// is relative, with `/` between folders, such as `slots/1.json`. The bytes
// are copied, so `data` may go once this returns.
//
// The client syncs the files before the game starts and after it ends.
// These calls also work when the client went away, and `bb_shutdown` waits
// until what you wrote is on the disk.
//
// # Safety
// `path` is a C string. `data` points to `size` bytes; it may be `NULL`
// when `size` is 0.
uint32_t bb_cloud_write(const char *path, const uint8_t *data, size_t size);

// Reads a cloud save. The completed event has the contents in `data`, or
// the error `BB_ERROR_NOT_FOUND`.
//
// # Safety
// `path` is a C string.
uint32_t bb_cloud_read(const char *path);

// Deletes a cloud save, here and in the cloud. Deleting one that does not
// exist succeeds.
//
// # Safety
// `path` is a C string.
uint32_t bb_cloud_delete(const char *path);

// The player's cloud saves. Completes with `files`: `path`, `size` and
// `modified_at` (seconds since 1970) of each.
uint32_t bb_cloud_list(void);

// Registers a dedicated server. It needs no `bb_init`.
//
// - `key`: the server key, or `NULL` to read the environment variable
//   `BEACONBOX_SERVER_KEY`.
// - `registration_json`: `name`, `region`, `game_port`, `query_port`, `map`,
//   `mode`, `max_players`, `net_version`; optional: `address`, `tags`,
//   `password_protected`, `build_id`.
//
// Returns 0 or a `BbError`.
//
// # Safety
// The arguments are C strings, or `NULL` where allowed.
int32_t bb_server_start(uint32_t abi_version, const char *key, const char *registration_json);

// Starts a server that is not in the server list: friends join
// it through **Join**, and it checks tickets with BeaconBox's public keys.
// It needs no key and no `bb_init`; a `BB_EVENT_KIND_SERVER_READY` event
// follows once the keys are in. It cannot report progress.
//
// - `game_id`: the game's ID from Publishing Studio.
// - `registration_json`: as for `bb_server_start`; it is what pings answer.
//
// The admins come from `BEACONBOX_SERVER_ADMINS`, and from
// `bb_server_add_admin`. Returns 0 or a `BbError`.
//
// # Safety
// The arguments are C strings.
int32_t bb_server_start_unlisted(uint32_t abi_version,
                                 const char *game_id,
                                 const char *registration_json);

// Lets `user_id` manage the server once their ticket was good, such as the
// player who hosts it. Returns 0 or a `BbError`.
//
// # Safety
// `user_id` is a C string.
int32_t bb_server_add_admin(const char *user_id);

// Whether `user_id` is on the server with a good ticket and may manage it:
// kick players, change the map.
//
// # Safety
// `user_id` is a C string.
bool bb_server_is_admin(const char *user_id);

// Lets players without a ticket in from the local network, for LAN play
// without the internet. Off by default: turn it on only in a game that
// wants it. Nothing proves who such players are, so they are never admins
// and their progress is not reported. Returns 0 or a `BbError`.
int32_t bb_server_allow_unverified_lan(bool allowed);

// A player without a ticket connected from `address` (an IP, without the
// port), and says they are `user_id` with `gamer_tag`, as their game knows
// from the BeaconBox client while it is offline. Let them in on 0; they are
// unverified (`bb_server_is_verified`). Otherwise `BB_ERROR_REFUSED`, and
// `bb_last_error` says why: not allowed, not from the local network, not a
// gamer tag, or already in with a ticket.
//
// # Safety
// The arguments are C strings.
int32_t bb_server_player_joined_unverified(const char *user_id,
                                           const char *gamer_tag,
                                           const char *address);

// Whether `user_id` is on the server with a good ticket. A player let in
// with `bb_server_player_joined_unverified` is not.
//
// # Safety
// `user_id` is a C string.
bool bb_server_is_verified(const char *user_id);

// Takes the server out of the list.
void bb_server_stop(void);

// Reports what a player did; `report_json` is that of
// `bb_report_progress`. A server may write every item. A
// `BB_EVENT_KIND_PLAYER_PROGRESS_REPORTED` event with this number follows;
// while BeaconBox is out of reach, the SDK keeps trying. Returns 0 when the
// call failed.
//
// # Safety
// The arguments are C strings.
uint32_t bb_server_report_progress(const char *user_id, const char *report_json);

// The port that answers pings, or 0 without a server.
uint16_t bb_server_query_port(void);

// A player connected and showed `ticket`. Let them in only after a ticket
// event with this number and error 0. Returns 0 when the call failed.
//
// # Safety
// `ticket` is a C string.
uint32_t bb_server_player_joined(const char *ticket);

// A player left. Returns 0 or a `BbError`.
//
// # Safety
// `user_id` is a C string.
int32_t bb_server_player_left(const char *user_id);

// The server changed: an object with any of `name`, `map`, `mode`, `tags`,
// `max_players` and `password_protected`. Returns 0 or a `BbError`.
//
// # Safety
// `update_json` is a C string.
int32_t bb_server_update(const char *update_json);

#ifdef __cplusplus
}  // extern "C"
#endif  // __cplusplus

#endif  /* BEACONBOX_SDK_H */
