class_name LobbyScreen
extends Control
## A BeaconBox lobby before a match: who is in it, their teams, who is
## ready, and the owner's mode and map. The owner starts the match on their
## own PC or on a server from the list.
##
## The lobby's settings are [code]mode[/code] and [code]map[/code]; each
## member's values are [code]team[/code] ("0" or "1") and [code]ready[/code]
## ("yes" or "no"). All of it is the game's own text: BeaconBox keeps it and
## tells every member, but never reads it.

## The owner starts the match: on their own PC for an empty
## [param server], otherwise on that server from the list.
signal start_chosen(server: Dictionary)
signal leave_chosen

const PRIVACIES: Array[String] = ["friends", "invited", "public"]
const _PRIVACY_NAMES: Array[String] = ["Friends can join", "Invited players only", "Anyone can join"]

const _ACCENT := Color("38bdf8")
const _MUTED := Color("8691a2")

var _title := Label.new()
var _status := Label.new()
var _members := VBoxContainer.new()
var _mode := OptionButton.new()
var _map := OptionButton.new()
var _privacy := OptionButton.new()
var _team := Button.new()
var _ready_button := Button.new()
var _start := Button.new()
var _servers := OptionButton.new()
var _refresh := Button.new()
var _server_list: Array = []
var _server_request := 0
var _lobby: Dictionary = {}


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	var center := CenterContainer.new()
	center.set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	add_child(center)
	var column := VBoxContainer.new()
	column.custom_minimum_size = Vector2(640, 0)
	column.add_theme_constant_override("separation", 12)
	center.add_child(column)

	_title.add_theme_font_size_override("font_size", 40)
	_title.add_theme_color_override("font_color", _ACCENT)
	column.add_child(_title)
	var hint := Label.new()
	hint.text = "Friends join from your profile in BeaconBox, or you invite them there."
	hint.add_theme_color_override("font_color", _MUTED)
	column.add_child(hint)

	var settings := HBoxContainer.new()
	column.add_child(settings)
	for mode_name in Match.MODE_NAMES:
		_mode.add_item(mode_name)
	_mode.item_selected.connect(func(_index: int) -> void: _change_settings())
	settings.add_child(_mode)
	for map_name in Arena.names():
		_map.add_item(map_name)
	_map.item_selected.connect(func(_index: int) -> void: _change_settings())
	settings.add_child(_map)
	for privacy_name in _PRIVACY_NAMES:
		_privacy.add_item(privacy_name)
	_privacy.item_selected.connect(
		func(index: int) -> void: BeaconBox.set_lobby_settings({}, PRIVACIES[index], 0)
	)
	settings.add_child(_privacy)

	column.add_child(_members)

	var mine := HBoxContainer.new()
	column.add_child(mine)
	_team.pressed.connect(_switch_team)
	mine.add_child(_team)
	_ready_button.pressed.connect(_toggle_ready)
	mine.add_child(_ready_button)
	var leave := Button.new()
	leave.text = "Leave the lobby"
	leave.pressed.connect(leave_chosen.emit)
	mine.add_child(leave)

	var start := HBoxContainer.new()
	column.add_child(start)
	_servers.custom_minimum_size.x = 360
	start.add_child(_servers)
	_refresh.text = "Refresh"
	_refresh.pressed.connect(_list_servers)
	start.add_child(_refresh)
	_start.text = "Start the match"
	_start.custom_minimum_size.y = 44
	_start.pressed.connect(_on_start_pressed)
	column.add_child(_start)

	_own_pc_only()
	_status.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_status.add_theme_color_override("font_color", Color("fbbf24"))
	column.add_child(_status)

	BeaconBox.lobby_changed.connect(show_lobby)
	BeaconBox.servers_listed.connect(_on_servers_listed)


## Shows [param lobby], as [method BeaconBox.get_lobby] gives it.
func show_lobby(lobby: Dictionary) -> void:
	_lobby = lobby
	if lobby.is_empty():
		return
	var owns := is_owner()
	var settings: Dictionary = lobby.settings
	var mode := maxi(Match.mode_named(settings.get("mode", "")), 0)
	_title.text = "Lobby · %s · %s" % [Match.MODE_NAMES[mode], settings.get("map", "")]
	_mode.select(mode)
	_map.select(maxi(Arena.names().find(settings.get("map", "")), 0))
	_privacy.select(maxi(PRIVACIES.find(lobby.privacy), 0))
	for control: Control in [_mode, _map, _privacy, _servers, _refresh, _start]:
		control.visible = owns
	var me := my_values()
	var teams := mode == Match.Mode.TEAM_RUSH
	_team.visible = teams
	_team.text = "Switch to team %s" % Match.TEAM_NAMES[1 - LobbyTeams.team_of(me)]
	_ready_button.text = "Not ready" if me.get("ready") == "yes" else "Ready"
	_show_members(teams, owns)
	var everyone_ready: bool = lobby.members.all(
		func(member: Dictionary) -> bool: return member.values.get("ready") == "yes"
	)
	_start.disabled = lobby.in_match or not everyone_ready or lobby.members.size() < Match.MIN_PLAYERS
	_status.text = (
		"The match is on." if lobby.in_match
		else "Waiting for everyone to be ready." if not everyone_ready
		else "Waiting for a second player." if lobby.members.size() < Match.MIN_PLAYERS
		else "Everyone is ready." if owns
		else "Everyone is ready: the owner starts the match."
	)


## Shows [param text] under the lobby until it changes.
func tell(text: String) -> void:
	if not text.is_empty():
		_status.text = text


## Asks for servers again; the owner sees those in the lobby's mode.
func refresh() -> void:
	show_lobby(BeaconBox.get_lobby())
	if is_owner():
		_list_servers()


func is_owner() -> bool:
	return not _lobby.is_empty() and _lobby.owner_id == BeaconBox.get_user().get("user_id", "")


## The player's own values in the lobby.
func my_values() -> Dictionary:
	var me: String = BeaconBox.get_user().get("user_id", "")
	for member: Dictionary in _lobby.get("members", []):
		if member.user_id == me:
			return member.values
	return {}


func _show_members(teams: bool, owns: bool) -> void:
	for child in _members.get_children():
		child.queue_free()
	for member: Dictionary in _lobby.members:
		var row := HBoxContainer.new()
		var tag := Label.new()
		var crown := " (owner)" if member.user_id == _lobby.owner_id else ""
		tag.text = "%s%s" % [member.gamer_tag, crown]
		tag.size_flags_horizontal = SIZE_EXPAND_FILL
		row.add_child(tag)
		if teams:
			var team := Label.new()
			var index := LobbyTeams.team_of(member.values)
			team.text = Match.TEAM_NAMES[index]
			team.add_theme_color_override("font_color", GameView.TEAM_COLORS[index])
			team.custom_minimum_size.x = 90
			row.add_child(team)
		var state := Label.new()
		state.text = "Ready" if member.values.get("ready") == "yes" else "Not ready"
		state.add_theme_color_override(
			"font_color", Color("34d399") if member.values.get("ready") == "yes" else _MUTED
		)
		state.custom_minimum_size.x = 100
		row.add_child(state)
		if owns:
			var kick := Button.new()
			kick.text = "Remove"
			kick.pressed.connect(BeaconBox.kick_member.bind(member.user_id))
			# The owner's own row keeps the room, so the columns line up.
			if member.user_id == _lobby.owner_id:
				kick.disabled = true
				kick.modulate.a = 0.0
			row.add_child(kick)
		_members.add_child(row)


func _change_settings() -> void:
	BeaconBox.set_lobby_settings(
		{"mode": Match.MODE_NAMES[_mode.selected], "map": Arena.names()[_map.selected]}, "", 0
	)
	_list_servers()


func _switch_team() -> void:
	var values := my_values().duplicate()
	values.team = str(1 - LobbyTeams.team_of(values))
	BeaconBox.set_member_values(values)


func _toggle_ready() -> void:
	var values := my_values().duplicate()
	values.ready = "no" if values.get("ready") == "yes" else "yes"
	BeaconBox.set_member_values(values)


func _list_servers() -> void:
	_server_request = BeaconBox.list_servers({"not_full": true, "sort": "ping"})
	_own_pc_only()


func _own_pc_only() -> void:
	_server_list = []
	_servers.clear()
	_servers.add_item("On your PC: friends connect to you")


func _on_servers_listed(request: int, servers: Array, _total: int) -> void:
	if request != _server_request:
		return
	var mode := Match.MODE_NAMES[_mode.selected]
	# A server plays its own mode: only those of the lobby's mode fit.
	for server: Dictionary in servers:
		if server.get("mode") == mode and not server.password_protected:
			_server_list.append(server)
			_servers.add_item("On %s   %s   %d/%d" % [
				server.name, server.map, server.players, server.max_players
			])


func _on_start_pressed() -> void:
	var index := _servers.selected
	start_chosen.emit({} if index <= 0 else _server_list[index - 1])
