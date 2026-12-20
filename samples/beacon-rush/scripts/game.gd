class_name Game
extends Node
## One running game. Practice and the server step the rules; a player on a
## server sends what they press and draws what the server says.
##
## The node has the same path on both sides, so Godot's RPCs find it.

## The map, the phase or the players changed (server and practice).
signal map_changed(map_name: String)
## A round the player was in ended (practice and player).
signal round_ended(won: bool, score: int)

enum Mode { PRACTICE, SERVER, PLAYER }

const _STATE_SECONDS := 1.0 / 20.0
const _INPUT_SECONDS := 1.0 / 30.0
## Bots have negative IDs; peers and the local player positive ones.
const LOCAL_ID := 1

var mode := Mode.PRACTICE
var rules: Match
## Whose view this is.
var my_id := LOCAL_ID

var _bots: Array[Bot] = []
var _names: Dictionary = {}
## Who plays, by peer (server).
var _users: Dictionary[int, String] = {}
var _since_state := 0.0
var _since_input := 0.0
var _dash := false
var _map := ""
var _phase := Match.Phase.WAITING


func start_practice(player_name: String, bots: int) -> void:
	mode = Mode.PRACTICE
	_open(Arena.names().pick_random())
	rules.add_fighter(LOCAL_ID, player_name)
	_add_bots(bots)


func start_server(map_name: String, bots: int) -> void:
	mode = Mode.SERVER
	_open(map_name)
	_add_bots(bots)
	BeaconBoxSession.player_joined.connect(_on_player_joined)
	BeaconBoxSession.player_left.connect(_on_player_left)


func start_player() -> void:
	mode = Mode.PLAYER
	my_id = multiplayer.get_unique_id()
	_open(Arena.names()[0])


func _open(map_name: String) -> void:
	rules = Match.new(map_name)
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
	if mode == Mode.PRACTICE:
		rules.set_input(LOCAL_ID, _pressed(), _dash)
		_dash = false
	for bot in _bots:
		bot.think(rules)
	rules.step(delta)
	_notice_round_end()
	if rules.arena.name != _map:
		_map = rules.arena.name
		map_changed.emit(_map)
	if mode == Mode.SERVER:
		_since_state += delta
		if _since_state >= _STATE_SECONDS:
			_since_state = 0.0
			_state.rpc(rules.snapshot())


func _notice_round_end() -> void:
	var ended := _phase == Match.Phase.PLAYING and rules.phase == Match.Phase.RESULTS
	_phase = rules.phase
	if ended and mode == Mode.SERVER:
		for peer_id in _users:
			BeaconBox.report_player_progress(_users[peer_id], RoundReport.of(rules, peer_id))
	elif ended and rules.fighters.has(my_id):
		round_ended.emit(rules.ranking()[0].id == my_id, int(rules.fighters[my_id].score))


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
	rules.add_fighter(peer_id, gamer_tag)
	# Empty on a server without BeaconBox.
	if not user_id.is_empty():
		_users[peer_id] = user_id
	_share_names()


func _on_player_left(peer_id: int, _user_id: String) -> void:
	_users.erase(peer_id)
	rules.remove_fighter(peer_id)
	_share_names()


func _share_names() -> void:
	var names := {}
	for fighter: Match.Fighter in rules.fighters.values():
		names[fighter.id] = fighter.name
	_roster.rpc(names)


@rpc("any_peer", "call_remote", "unreliable_ordered")
func _press(move: Vector2) -> void:
	if mode == Mode.SERVER:
		rules.set_input(multiplayer.get_remote_sender_id(), move, false)


@rpc("any_peer", "call_remote", "reliable")
func _press_dash(move: Vector2) -> void:
	if mode == Mode.SERVER:
		rules.set_input(multiplayer.get_remote_sender_id(), move, true)


@rpc("authority", "call_remote", "reliable")
func _roster(names: Dictionary) -> void:
	_names = names


@rpc("authority", "call_remote", "unreliable_ordered")
func _state(data: Array) -> void:
	if mode == Mode.PLAYER and rules != null:
		rules.apply(data, _names)
