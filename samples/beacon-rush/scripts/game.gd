class_name Game
extends Node
## One running game. Practice, the server and a player who hosts step the
## rules; a player on a server sends what they press and draws what the
## server says.
##
## The node has the same path on both sides, so Godot's RPCs find it.

## The map, the phase or the players changed (server and practice).
signal map_changed(map_name: String)
## A round the player was in ended (practice, host and player).
signal round_ended(won: bool, score: int)
## The players changed (player and host). [param open_to_friends]: the server is not
## in the list, so friends find it through this player's Join button.
signal roster_changed(players: int, open_to_friends: bool)
## The server let this player manage it, or no longer does (player).
signal admin_changed(is_admin: bool)
## A game of [member single_round] showed its results (host).
signal match_over

## HOST: the server, in a player's game, and the player plays in it.
enum Mode { PRACTICE, SERVER, PLAYER, HOST }

const _STATE_SECONDS := 1.0 / 20.0
const _INPUT_SECONDS := 1.0 / 30.0
## Bots have negative IDs; peers and the local player positive ones.
const LOCAL_ID := 1

var mode := Mode.PRACTICE
var rules: Match
## Whose view this is.
var my_id := LOCAL_ID
## On a server outside the list, players open it to their friends.
var open_to_friends := false
## Who plays, by ID, bots included (player and host).
var names: Dictionary = {}
## Whether this player may kick others and change the map.
var is_admin := false
## A lobby's match: one round, then everyone goes back to the lobby (host).
var single_round := false

var _bots: Array[Bot] = []
## Who plays, by peer (server).
var _users: Dictionary[int, String] = {}
## Teams chosen in a lobby, by user ID (host).
var _teams: Dictionary = {}
var _since_state := 0.0
var _since_input := 0.0
var _dash := false
var _map := ""
var _phase := Match.Phase.WAITING


func start_practice(player_name: String, bots: int, game_mode := Match.Mode.RUSH) -> void:
	mode = Mode.PRACTICE
	_open(Arena.names().pick_random(), game_mode)
	rules.add_fighter(LOCAL_ID, player_name)
	_add_bots(bots)


func start_server(map_name: String, bots: int, game_mode := Match.Mode.RUSH) -> void:
	mode = Mode.SERVER
	_open(map_name, game_mode)
	_add_bots(bots)
	BeaconBoxSession.player_joined.connect(_on_player_joined)
	BeaconBoxSession.player_left.connect(_on_player_left)


## The player's own game is the server, for friends who join it. A lobby
## gives the map and the [param teams] by user ID; the host's own is
## [param my_team].
func start_host(
	player_name: String, bots: int, game_mode := Match.Mode.RUSH, map_name := "",
	teams := {}, my_team := -1
) -> void:
	mode = Mode.HOST
	is_admin = true
	_teams = teams
	_open(map_name if map_name in Arena.names() else Arena.names().pick_random(), game_mode)
	rules.add_fighter(LOCAL_ID, player_name, false, my_team)
	_add_bots(bots)
	BeaconBoxSession.player_joined.connect(_on_player_joined)
	BeaconBoxSession.player_left.connect(_on_player_left)
	_share_names()


## Removes a player from the game (admins only).
func kick(peer_id: int) -> void:
	if mode == Mode.HOST:
		_kick(peer_id)
	elif mode == Mode.PLAYER and is_admin:
		_ask_kick.rpc_id(1, peer_id)


## Moves everyone to the next map (admins only).
func next_map() -> void:
	if mode == Mode.HOST:
		_next_map()
	elif mode == Mode.PLAYER and is_admin:
		_ask_next_map.rpc_id(1)


func start_player() -> void:
	mode = Mode.PLAYER
	my_id = multiplayer.get_unique_id()
	_open(Arena.names()[0])


func _open(map_name: String, game_mode := Match.Mode.RUSH) -> void:
	rules = Match.new(map_name, game_mode)
	_map = rules.arena.name


func _add_bots(count: int) -> void:
	for index in mini(count, Match.MAX_PLAYERS - 1):
		rules.add_fighter(-index - 1, Bot.NAMES[index], true)
		_bots.append(Bot.new(-index - 1))


func _unhandled_input(event: InputEvent) -> void:
	if mode == Mode.SERVER:
		return
	var key := event as InputEventKey
	var button := event as InputEventMouseButton
	if key != null and key.pressed and not key.echo and key.physical_keycode == KEY_SPACE:
		_dash = true
	elif button != null and button.pressed and button.button_index == MOUSE_BUTTON_LEFT:
		_dash = true


func _physics_process(delta: float) -> void:
	if rules == null:
		return
	if mode == Mode.PLAYER:
		rules.glide(delta)
		_send_input(delta)
		_notice_round_end()
		return
	if mode == Mode.PRACTICE or mode == Mode.HOST:
		rules.set_input(LOCAL_ID, _pressed(), _dash)
		_dash = false
	for bot in _bots:
		bot.think(rules)
	rules.step(delta)
	_notice_round_end()
	if rules.arena.name != _map:
		_map = rules.arena.name
		map_changed.emit(_map)
	if mode == Mode.SERVER or mode == Mode.HOST:
		_since_state += delta
		if _since_state >= _STATE_SECONDS:
			_since_state = 0.0
			_state.rpc(rules.snapshot())


func _notice_round_end() -> void:
	var ended := _phase == Match.Phase.PLAYING and rules.phase == Match.Phase.RESULTS
	var shown := _phase == Match.Phase.RESULTS and rules.phase != Match.Phase.RESULTS
	_phase = rules.phase
	if shown and single_round and mode == Mode.HOST:
		# Not now: whoever listens may free this game.
		match_over.emit.call_deferred()
	# A player's game cannot vouch for rounds: only a server with a key
	# reports them.
	if ended and mode == Mode.SERVER:
		for peer_id in _users:
			# Nothing proves who a fighter let in without a ticket is.
			if BeaconBoxSession.is_verified(peer_id):
				BeaconBox.report_player_progress(_users[peer_id], RoundReport.of(rules, peer_id))
	elif ended and rules.fighters.has(my_id):
		round_ended.emit(rules.has_won(my_id), int(rules.fighters[my_id].score))


func _pressed() -> Vector2:
	var move := Vector2.ZERO
	if Input.is_physical_key_pressed(KEY_A) or Input.is_key_pressed(KEY_LEFT):
		move.x -= 1
	if Input.is_physical_key_pressed(KEY_D) or Input.is_key_pressed(KEY_RIGHT):
		move.x += 1
	if Input.is_physical_key_pressed(KEY_W) or Input.is_key_pressed(KEY_UP):
		move.y -= 1
	if Input.is_physical_key_pressed(KEY_S) or Input.is_key_pressed(KEY_DOWN):
		move.y += 1
	return move.limit_length(1.0)


func _send_input(delta: float) -> void:
	_since_input += delta
	if _dash:
		# A lost packet would swallow it.
		_press_dash.rpc_id(1, _pressed())
		_dash = false
	if _since_input >= _INPUT_SECONDS:
		_since_input = 0.0
		_press.rpc_id(1, _pressed())


func _on_player_joined(peer_id: int, user_id: String, gamer_tag: String) -> void:
	# A bot makes room on a full map.
	if rules.fighters.size() >= Match.MAX_PLAYERS and not _bots.is_empty():
		rules.remove_fighter(-_bots.size())
		_bots.pop_back()
	rules.add_fighter(peer_id, gamer_tag, false, _teams.get(user_id, -1))
	# Empty on a server without BeaconBox.
	if not user_id.is_empty():
		_users[peer_id] = user_id
	_share_names()
	_tell_admin.rpc_id(peer_id, BeaconBoxSession.is_admin(peer_id))


func _on_player_left(peer_id: int, _user_id: String) -> void:
	_users.erase(peer_id)
	rules.remove_fighter(peer_id)
	_share_names()


func _share_names() -> void:
	names = {}
	for fighter: Match.Fighter in rules.fighters.values():
		names[fighter.id] = fighter.name
	_roster.rpc(names, mode == Mode.SERVER and open_to_friends)
	if mode == Mode.HOST:
		roster_changed.emit(names.size(), false)


func _kick(peer_id: int) -> void:
	if peer_id != LOCAL_ID and BeaconBoxSession.players.has(peer_id):
		multiplayer.multiplayer_peer.disconnect_peer(peer_id)


func _next_map() -> void:
	var maps := Arena.names()
	rules.load_map(maps[(maps.find(rules.arena.name) + 1) % maps.size()])


func _sender_is_admin() -> bool:
	var sender := multiplayer.get_remote_sender_id()
	return (mode == Mode.SERVER or mode == Mode.HOST) and BeaconBoxSession.is_admin(sender)


@rpc("any_peer", "call_remote", "reliable")
func _ask_kick(peer_id: int) -> void:
	if _sender_is_admin():
		_kick(peer_id)


@rpc("any_peer", "call_remote", "reliable")
func _ask_next_map() -> void:
	if _sender_is_admin():
		_next_map()


@rpc("authority", "call_remote", "reliable")
func _tell_admin(admin: bool) -> void:
	is_admin = admin
	admin_changed.emit(admin)


@rpc("any_peer", "call_remote", "unreliable_ordered")
func _press(move: Vector2) -> void:
	if mode == Mode.SERVER:
		rules.set_input(multiplayer.get_remote_sender_id(), move, false)


@rpc("any_peer", "call_remote", "reliable")
func _press_dash(move: Vector2) -> void:
	if mode == Mode.SERVER:
		rules.set_input(multiplayer.get_remote_sender_id(), move, true)


@rpc("authority", "call_remote", "reliable")
func _roster(new_names: Dictionary, open: bool) -> void:
	names = new_names
	open_to_friends = open
	roster_changed.emit(names.size(), open)


@rpc("authority", "call_remote", "unreliable_ordered")
func _state(data: Array) -> void:
	if mode == Mode.PLAYER and rules != null:
		rules.apply(data, names)
