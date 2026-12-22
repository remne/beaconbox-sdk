class_name Menu
extends Control
## The start screen: practice, the server list, and messages.

signal practice_chosen
signal host_chosen(password: String)
signal server_chosen(address: String, server_id: String, password: String)

## Where a player who hosts listens; pings come on the next port.
const HOST_PORT := 7777

const _ACCENT := Color("38bdf8")
const _MUTED := Color("8691a2")

## What the menu shows of the player; set before it enters the tree.
var career: Career

var _message := Label.new()
var _player := Label.new()
var _record := Label.new()
var _list := VBoxContainer.new()
var _password := LineEdit.new()
var _refresh := Button.new()
var _request := 0


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	var center := CenterContainer.new()
	center.set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	add_child(center)
	var column := VBoxContainer.new()
	column.custom_minimum_size = Vector2(640, 0)
	column.add_theme_constant_override("separation", 14)
	center.add_child(column)

	var title := Label.new()
	title.text = "Beacon Rush"
	title.add_theme_font_size_override("font_size", 56)
	title.add_theme_color_override("font_color", _ACCENT)
	column.add_child(title)
	var rules := Label.new()
	rules.text = (
		"Stand alone in a circle to claim its beacon. Every beacon you hold scores.\n"
		+ "Move with WASD or the arrow keys. Dash with Space or a click: it knocks others back."
	)
	rules.add_theme_color_override("font_color", _MUTED)
	column.add_child(rules)
	column.add_child(_player)
	_record.add_theme_color_override("font_color", _MUTED)
	column.add_child(_record)

	var practice := Button.new()
	practice.text = "Practice against bots"
	practice.custom_minimum_size.y = 44
	practice.pressed.connect(practice_chosen.emit)
	column.add_child(practice)

	var host := Button.new()
	host.text = "Host a game for friends"
	host.custom_minimum_size.y = 44
	host.pressed.connect(func() -> void: host_chosen.emit(_password.text))
	column.add_child(host)
	var hint := Label.new()
	hint.text = (
		"Friends join you through BeaconBox. Forward UDP ports %d and %d in your router "
		+ "to this computer. The password below applies, if you type one."
	) % [HOST_PORT, HOST_PORT + 1]
	hint.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	hint.add_theme_color_override("font_color", _MUTED)
	column.add_child(hint)

	var row := HBoxContainer.new()
	column.add_child(row)
	var heading := Label.new()
	heading.text = "Servers"
	heading.size_flags_horizontal = SIZE_EXPAND_FILL
	row.add_child(heading)
	_password.placeholder_text = "Password, if one is needed"
	_password.secret = true
	_password.custom_minimum_size.x = 240
	row.add_child(_password)
	_refresh.text = "Refresh"
	_refresh.pressed.connect(refresh)
	row.add_child(_refresh)
	column.add_child(_list)

	_message.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_message.add_theme_color_override("font_color", Color("fbbf24"))
	column.add_child(_message)

	BeaconBox.logged_in.connect(_on_logged_in)
	BeaconBox.servers_listed.connect(_on_servers_listed)
	BeaconBox.request_failed.connect(_on_request_failed)
	_on_logged_in(BeaconBox.get_user())
	career.changed.connect(_show_career)
	_show_career()


## Shows [param text] under the list.
func tell(text: String) -> void:
	_message.text = text


## Asks BeaconBox for the servers again.
func refresh() -> void:
	_request = BeaconBox.list_servers({"friends_first": true, "refresh": true})
	_say("Looking for servers…" if _request != 0 else "Start the game from BeaconBox to see servers.")


func _show_career() -> void:
	_record.text = (
		"No rounds played yet" if career.rounds == 0
		else "%d rounds, %d won, best score %d" % [career.rounds, career.wins, career.best]
	)


func _on_logged_in(user: Dictionary) -> void:
	_player.text = "Playing as %s" % user.get("gamer_tag", "a guest")
	if visible:
		refresh()


func _on_request_failed(request: int, _code: int, message: String) -> void:
	if request == _request and request != 0:
		_say(message)


func _on_servers_listed(request: int, servers: Array, _total: int) -> void:
	if request != _request:
		return
	if servers.is_empty():
		_say("No servers are online.")
		return
	_clear()
	for server: Dictionary in servers:
		var button := Button.new()
		var ping: Variant = server.get("ping_ms")
		button.text = "%s%s%s   %s   %d/%d   %s" % [
			"[password] " if server.password_protected else "",
			"[community] " if server.get("operator") == "community" else "", server.name, server.map,
			server.players, server.max_players, "%d ms" % ping if ping != null else "no answer",
		]
		button.alignment = HORIZONTAL_ALIGNMENT_LEFT
		button.disabled = server.players >= server.max_players
		button.pressed.connect(
			func() -> void:
				server_chosen.emit(
					"%s:%d" % [server.address, server.game_port], server.server_id, _password.text
				)
		)
		_list.add_child(button)


func _say(text: String) -> void:
	_clear()
	var label := Label.new()
	label.text = text
	label.add_theme_color_override("font_color", _MUTED)
	_list.add_child(label)


func _clear() -> void:
	for child in _list.get_children():
		child.queue_free()
