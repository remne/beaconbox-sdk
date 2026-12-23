extends Node
## Starts as a dedicated server or with the menu, and moves between the menu,
## a lobby and a game.

const _PRACTICE_BOTS := 3
## Company for a host alone; each friend who joins takes a bot's place.
const _HOST_BOTS := 2

var _menu: Menu
var _game: Game
var _view: GameView
var _save: CareerSave
var _leave := Button.new()
var _notice := Label.new()
var _admin: AdminPanel
## The server this player is on, and its password.
var _target := ""
var _target_password := ""
## This player opened the server to their friends.
var _shared := false
var _lobby_screen: LobbyScreen
## The game is the match of the player's lobby.
var _lobby_match := false
## The owner's request to send everyone to a server.
var _start_request := 0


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
	_menu.host_chosen.connect(_host)
	_menu.lobby_chosen.connect(_create_lobby)
	_lobby_screen = LobbyScreen.new()
	add_child(_lobby_screen)
	_lobby_screen.hide()
	_lobby_screen.start_chosen.connect(_start_lobby_match)
	_lobby_screen.leave_chosen.connect(BeaconBox.leave_lobby)
	_leave.text = "Leave"
	_leave.position = Vector2(12, 12)
	_leave.focus_mode = Control.FOCUS_NONE
	_leave.pressed.connect(_leave_game)
	add_child(_leave)
	_leave.hide()
	_notice.position = Vector2(12, 56)
	_notice.add_theme_color_override("font_color", Color("fbbf24"))
	add_child(_notice)
	_notice.hide()
	BeaconBox.host_unreachable.connect(_on_host_unreachable)
	# Join in the BeaconBox client, before or while the game runs.
	BeaconBox.join_requested.connect(_join.bind(""))
	# Lobbies: a friend's from the BeaconBox client, the match's address,
	# and the way back.
	BeaconBox.lobby_join_requested.connect(BeaconBox.join_lobby)
	BeaconBox.lobby_entered.connect(_on_lobby_entered)
	BeaconBox.lobby_left.connect(_on_lobby_left)
	BeaconBox.lobby_match_started.connect(_on_lobby_match_started)
	BeaconBox.lobby_match_ended.connect(_on_lobby_match_ended)
	# BeaconBox may refuse the match, for example a listen server when the
	# game allows none: the owner is back in the lobby with the reason.
	BeaconBox.request_failed.connect(_on_request_failed)
	BeaconBoxSession.lobby_match_failed.connect(_on_lobby_match_failed)
	# A LAN party without the internet still plays: fighters from the local
	# network come in without a ticket, unverified, and nothing is reported
	# for them.
	BeaconBoxSession.allow_unverified_lan = true
	BeaconBoxSession.joined.connect(_on_joined)
	BeaconBoxSession.join_failed.connect(_show_menu)
	BeaconBoxSession.left.connect(_show_menu.bind("The connection to the server ended."))
	BeaconBox.set_rich_presence("In the menu")


func _unhandled_key_input(event: InputEvent) -> void:
	if event.is_action_pressed("ui_cancel") and _game != null and _leave.visible:
		_leave_game()


func _leave_game() -> void:
	# The owner of a lobby takes everyone back to it.
	if _lobby_match and _lobby_screen.is_owner():
		BeaconBox.end_lobby_match()
	_show_menu("")


func _practice() -> void:
	_close_game()
	_open_game()
	_game.start_practice(
		BeaconBox.get_user().get("gamer_tag", "You"), _PRACTICE_BOTS, _menu.chosen_mode()
	)
	_show_game("Practice")


func _host(password: String) -> void:
	_show_menu("")
	var mode := _menu.chosen_mode()
	var problem := BeaconBoxSession.host_for_friends(
		Menu.HOST_PORT, Match.MAX_PLAYERS - 1, password, {"mode": Match.MODE_NAMES[mode]}
	)
	if not problem.is_empty():
		_menu.tell("You cannot host: %s" % problem)
		return
	_open_game()
	_game.start_host(BeaconBox.get_user().get("gamer_tag", "You"), _HOST_BOTS, mode)
	_game.map_changed.connect(
		func(map: String) -> void: BeaconBox.update_server({"map": map})
	)
	_show_game("Hosting a game")


func _join(address: String, server_id: String, password: String) -> void:
	_show_menu("Joining %s…" % address)
	_target = address
	_target_password = password
	BeaconBoxSession.join(address, server_id, password)


func _create_lobby() -> void:
	var settings := {"mode": Match.MODE_NAMES[_menu.chosen_mode()], "map": Arena.names()[0]}
	if BeaconBox.create_lobby(Match.MAX_PLAYERS, "friends", settings) == 0:
		_menu.tell("Start the game from BeaconBox to use lobbies.")


func _on_lobby_entered(lobby: Dictionary) -> void:
	BeaconBox.set_member_values(LobbyTeams.values_for_newcomer(lobby))
	_show_menu("")


func _on_lobby_left(_lobby_id: String, reason: String) -> void:
	# Practice goes on; anything else ends in the menu.
	if _game != null and not _lobby_match:
		_lobby_screen.hide()
		return
	var why := {
		"kicked": "The owner removed you from the lobby.",
		"idle": "The lobby closed: nothing happened in it for a long time.",
	}
	_show_menu(why.get(reason, ""))


## The owner starts the match on their own PC, or sends everyone to a
## server; members are sent there with [signal BeaconBox.lobby_match_started].
func _start_lobby_match(server: Dictionary) -> void:
	var lobby := BeaconBox.get_lobby()
	if not server.is_empty():
		_start_request = BeaconBox.start_lobby_match(
			"%s:%d" % [server.address, server.game_port], server.server_id, false
		)
		return
	var mode := maxi(Match.mode_named(lobby.settings.get("mode", "")), 0)
	var map: String = lobby.settings.get("map", "")
	var problem := BeaconBoxSession.host_lobby_match(
		Menu.HOST_PORT, Match.MAX_PLAYERS - 1, "", {"mode": Match.MODE_NAMES[mode], "map": map}
	)
	if not problem.is_empty():
		_lobby_screen.tell("You cannot host: %s" % problem)
		return
	_open_game()
	_game.single_round = true
	_game.start_host(
		BeaconBox.get_user().get("gamer_tag", "You"), 0, mode, map,
		LobbyTeams.teams_of(lobby), LobbyTeams.team_of(_lobby_screen.my_values())
	)
	_game.match_over.connect(_leave_game)
	_lobby_match = true
	_show_game("In a lobby match")


func _on_lobby_match_started(connect: String, server_id: String) -> void:
	_join(connect, server_id, "")
	_lobby_match = true


func _on_request_failed(request: int, _code: int, message: String) -> void:
	if request == _start_request and request != 0:
		_start_request = 0
		_lobby_screen.tell("The match did not start: %s" % message)


func _on_lobby_match_failed(message: String) -> void:
	_show_menu("The match did not start: %s" % message)


func _on_lobby_match_ended() -> void:
	if _lobby_match:
		_show_menu("")


func _on_joined() -> void:
	_open_game()
	_game.roster_changed.connect(_on_roster_changed)
	_game.start_player()
	_show_game("On a server")


## A server outside the list is found through its players: this one tells
## friends where it is.
func _on_roster_changed(players: int, open_to_friends: bool) -> void:
	if open_to_friends and _game.mode == Game.Mode.PLAYER:
		BeaconBox.set_joinable(
			_target, players, maxi(players, Match.MAX_PLAYERS), not _target_password.is_empty()
		)
		_shared = true


func _on_host_unreachable() -> void:
	if _game != null and _game.mode == Game.Mode.HOST:
		_notice.text = (
			"A friend could not reach your game. Forward UDP ports %d and %d in your router "
			+ "to this computer."
		) % [Menu.HOST_PORT, Menu.HOST_PORT + 1]
		_notice.show()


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
	_admin = AdminPanel.new()
	_admin.game = _game
	add_child(_admin)
	_menu.hide()
	_lobby_screen.hide()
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
	if _shared:
		BeaconBox.clear_joinable()
		_shared = false
	_notice.hide()
	_leave.hide()
	_lobby_match = false
	# A player in a lobby goes back to it.
	if not BeaconBox.get_lobby().is_empty():
		_menu.hide()
		_lobby_screen.show()
		_lobby_screen.refresh()
		_lobby_screen.tell(message)
		BeaconBox.set_rich_presence("In a lobby")
		return
	_lobby_screen.hide()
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
	if _admin != null:
		_admin.free()
		_admin = null


func _serve(arguments: PackedStringArray) -> void:
	var options := ServerOptions.new()
	var problem := options.read(arguments)
	if problem.is_empty():
		_log_server()
		_open_game()
		_game.start_server(
			options.values.map, options.number("bots"), Match.mode_named(options.values.mode)
		)
		_game.map_changed.connect(
			func(map: String) -> void: BeaconBox.update_server({"map": map})
		)
		if options.unverified:
			problem = BeaconBoxSession.host_unverified(
				options.number("port"), options.number("max-players"), options.values.password
			)
		elif options.unlisted:
			_game.open_to_friends = true
			problem = BeaconBoxSession.host_unlisted(
				options.registration(), options.values["game-id"], options.values.password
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
