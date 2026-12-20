extends Node
## Starts as a dedicated server or with the menu, and moves between the menu
## and a game.

const _PRACTICE_BOTS := 3

var _menu: Menu
var _game: Game
var _view: GameView
var _save: CareerSave
var _leave := Button.new()


func _ready() -> void:
	var arguments := OS.get_cmdline_user_args()
	if ServerOptions.is_server(arguments):
		_serve(arguments)
		return
	_save = CareerSave.new()
	add_child(_save)
	_menu = Menu.new()
	_menu.career = _save.career
	add_child(_menu)
	_menu.practice_chosen.connect(_practice)
	_menu.server_chosen.connect(_join)
	_leave.text = "Leave"
	_leave.position = Vector2(12, 12)
	_leave.focus_mode = Control.FOCUS_NONE
	_leave.pressed.connect(_show_menu.bind(""))
	add_child(_leave)
	_leave.hide()
	# Join in the BeaconBox client, before or while the game runs.
	BeaconBox.join_requested.connect(_join.bind(""))
	BeaconBoxSession.joined.connect(_on_joined)
	BeaconBoxSession.join_failed.connect(_show_menu)
	BeaconBoxSession.left.connect(_show_menu.bind("The connection to the server ended."))
	BeaconBox.set_rich_presence("In the menu")


func _unhandled_key_input(event: InputEvent) -> void:
	if event.is_action_pressed("ui_cancel") and _game != null and _leave.visible:
		_show_menu("")


func _practice() -> void:
	_close_game()
	_open_game()
	_game.start_practice(BeaconBox.get_user().get("gamer_tag", "You"), _PRACTICE_BOTS)
	_show_game("Practice")


func _join(address: String, server_id: String, password: String) -> void:
	_show_menu("Joining %s…" % address)
	BeaconBoxSession.join(address, server_id, password)


func _on_joined() -> void:
	_open_game()
	_game.start_player()
	_show_game("On a server")


func _open_game() -> void:
	_game = Game.new()
	_game.name = "Game"
	add_child(_game)


func _show_game(presence: String) -> void:
	_game.round_ended.connect(_on_round_ended)
	_view = GameView.new()
	_view.game = _game
	add_child(_view)
	move_child(_view, 0)
	_menu.hide()
	_leave.show()
	BeaconBox.set_rich_presence(presence)


func _on_round_ended(won: bool, score: int) -> void:
	_save.add_round(won, score)
	# Everything players compete for is reported by the server.
	if _game.mode == Game.Mode.PRACTICE:
		BeaconBox.unlock_achievement(RoundReport.PRACTICE)


func _show_menu(message: String) -> void:
	_close_game()
	BeaconBoxSession.leave()
	_leave.hide()
	_menu.show()
	_menu.tell(message)
	_menu.refresh()
	BeaconBox.set_rich_presence("In the menu")


func _close_game() -> void:
	if _game == null:
		return
	# At once, so the next game gets the same node path.
	_game.free()
	_game = null
	_view.free()
	_view = null


func _serve(arguments: PackedStringArray) -> void:
	var options := ServerOptions.new()
	var problem := options.read(arguments)
	if problem.is_empty():
		_log_server()
		_open_game()
		_game.start_server(options.values.map, options.number("bots"))
		_game.map_changed.connect(
			func(map: String) -> void: BeaconBox.update_server({"map": map})
		)
		if options.unverified:
			problem = BeaconBoxSession.host_unverified(
				options.number("port"), options.number("max-players"), options.values.password
			)
		else:
			problem = BeaconBoxSession.host(options.registration(), options.values.password)
	if not problem.is_empty():
		printerr("The server cannot start: %s" % problem)
		get_tree().quit(1)
		return
	print("Beacon Rush server on port %d (UDP)" % options.number("port"))


func _log_server() -> void:
	BeaconBox.server_registered.connect(
		func(server_id: String, address: String) -> void:
			print("Registered as %s at %s" % [server_id, address])
	)
	BeaconBox.server_unreachable.connect(
		func(message: String) -> void: printerr("BeaconBox is out of reach: %s" % message)
	)
	BeaconBox.server_refused.connect(
		func(message: String) -> void: printerr("BeaconBox does not list the server: %s" % message)
	)
	BeaconBox.player_progress_failed.connect(
		func(_report: int, message: String) -> void: printerr("A round was not counted: %s" % message)
	)
	BeaconBox.player_progress_reported.connect(
		func(_report: int, result: Dictionary) -> void:
			for refused: Dictionary in result.refused:
				printerr("%s was not counted: %s" % [refused.api_name, refused.reason])
	)
	BeaconBox.server_closed.connect(
		func() -> void:
			printerr("The server key was revoked or the game suspended.")
			get_tree().quit(1)
	)
	BeaconBoxSession.player_joined.connect(
		func(_peer: int, _user: String, gamer_tag: String) -> void: print("%s joined" % gamer_tag)
	)
	BeaconBoxSession.player_left.connect(
		func(_peer: int, user_id: String) -> void: print("%s left" % user_id)
	)
