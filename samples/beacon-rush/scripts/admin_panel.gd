class_name AdminPanel
extends VBoxContainer
## What an admin of the server sees: the next map, and a kick for each
## player. Admins come from the server's --admins= list; a player who hosts
## is one (FR-SDK-23).

const _MUTED := Color("8691a2")

var game: Game


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_TOP_RIGHT)
	position = Vector2(get_viewport_rect().size.x - 220, 12)
	custom_minimum_size.x = 200
	game.roster_changed.connect(func(_players: int, _open: bool) -> void: _fill())
	game.admin_changed.connect(func(_admin: bool) -> void: _fill())
	_fill()


func _fill() -> void:
	for child in get_children():
		child.queue_free()
	visible = game.is_admin
	if not game.is_admin:
		return
	var title := Label.new()
	title.text = "Admin"
	title.add_theme_color_override("font_color", _MUTED)
	add_child(title)
	add_child(_button("Next map", game.next_map))
	for id: int in game.names:
		# Bots have negative IDs, the host 1.
		if id > Game.LOCAL_ID and id != game.my_id:
			add_child(_button("Kick %s" % game.names[id], game.kick.bind(id)))


func _button(text: String, action: Callable) -> Button:
	var button := Button.new()
	button.text = text
	button.focus_mode = Control.FOCUS_NONE
	button.pressed.connect(action)
	return button
