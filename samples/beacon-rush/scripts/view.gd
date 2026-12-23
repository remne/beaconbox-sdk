class_name GameView
extends Node2D
## Draws a game: the arena, the beacons, the players and the score.

const PLAYER_COLORS: Array[Color] = [
	Color("38bdf8"), Color("fbbf24"), Color("34d399"), Color("f87171"),
	Color("a78bfa"), Color("f472b6"), Color("fb923c"), Color("e6edf3"),
]
## Team Rush: Blue and Amber, the first two player colors.
const TEAM_COLORS: Array[Color] = [Color("38bdf8"), Color("fbbf24")]
const _FLOOR := Color("121721")
const _GRID := Color("18202c")
const _WALL := Color("202a39")
const _WALL_EDGE := Color("2e3b4f")
const _TEXT := Color("e6edf3")
const _MUTED := Color("8691a2")
const _MARGIN := 24.0
const _TOP := 64.0

var game: Game

var _font := ThemeDB.fallback_font
var _time := 0.0


func _process(delta: float) -> void:
	_time += delta
	var room := get_viewport_rect().size - Vector2(_MARGIN * 2, _TOP + _MARGIN)
	var zoom := minf(room.x / Arena.SIZE.x, room.y / Arena.SIZE.y)
	scale = Vector2(zoom, zoom)
	position = Vector2(
		(get_viewport_rect().size.x - Arena.SIZE.x * zoom) / 2,
		_TOP + (room.y - Arena.SIZE.y * zoom) / 2
	)
	queue_redraw()


func _draw() -> void:
	if game == null or game.rules == null:
		return
	var rules := game.rules
	_draw_floor(rules.arena)
	for beacon in rules.beacons:
		_draw_beacon(rules, beacon)
	for wall in rules.arena.walls:
		draw_rect(wall, _WALL)
		draw_rect(wall, _WALL_EDGE, false, 2.0)
	for fighter: Match.Fighter in rules.fighters.values():
		_draw_fighter(rules, fighter)
	_draw_score(rules)


func _draw_floor(arena: Arena) -> void:
	var area := Rect2(Vector2.ZERO, Arena.SIZE)
	draw_rect(area, _FLOOR)
	for x in range(100, int(arena.SIZE.x), 100):
		draw_line(Vector2(x, 0), Vector2(x, Arena.SIZE.y), _GRID, 1.0)
	for y in range(100, int(arena.SIZE.y), 100):
		draw_line(Vector2(0, y), Vector2(Arena.SIZE.x, y), _GRID, 1.0)
	draw_rect(area, _WALL_EDGE, false, 2.0)


func _color_of(rules: Match, id: int) -> Color:
	var fighter: Match.Fighter = rules.fighters.get(id)
	return _MUTED if fighter == null else _fighter_color(rules, fighter)


## In Team Rush a fighter wears their team's color.
static func _fighter_color(rules: Match, fighter: Match.Fighter) -> Color:
	if rules.mode == Match.Mode.TEAM_RUSH:
		return TEAM_COLORS[fighter.team]
	return PLAYER_COLORS[fighter.slot % PLAYER_COLORS.size()]


func _draw_beacon(rules: Match, beacon: Match.Beacon) -> void:
	var color := _color_of(rules, beacon.owner)
	var owned := beacon.owner != 0
	draw_circle(beacon.position, Arena.BEACON_RADIUS, Color(color, 0.12 if owned else 0.05))
	draw_arc(beacon.position, Arena.BEACON_RADIUS, 0, TAU, 64, Color(color, 0.5), 2.0, true)
	if owned:
		# The beam turns, like the one in the BeaconBox logo.
		var angle := fmod(_time, TAU)
		var beam := PackedVector2Array([beacon.position])
		for step in 7:
			beam.append(
				beacon.position
				+ Vector2.from_angle(angle + (step - 3) * 0.08) * Arena.BEACON_RADIUS
			)
		draw_colored_polygon(beam, Color(color, 0.35))
	draw_circle(beacon.position, 12, color)
	if beacon.progress > 0.0:
		draw_arc(
			beacon.position, Arena.BEACON_RADIUS - 8, -PI / 2, -PI / 2 + TAU * beacon.progress, 48,
			_color_of(rules, beacon.claimer), 6.0, true
		)


func _draw_fighter(rules: Match, fighter: Match.Fighter) -> void:
	var color := _fighter_color(rules, fighter)
	if fighter.out:
		# Out of a round of Knockout: a ghost that waits.
		draw_arc(fighter.position, Match.PLAYER_RADIUS, 0, TAU, 40, Color(color, 0.35), 2.0, true)
		draw_string(
			_font, fighter.position + Vector2(-100, -Match.PLAYER_RADIUS - 12), fighter.name,
			HORIZONTAL_ALIGNMENT_CENTER, 200, 18, _MUTED
		)
		return
	if fighter.dash_left > 0.0:
		var trail := fighter.velocity.normalized() * 60.0
		draw_line(fighter.position - trail, fighter.position, Color(color, 0.35), 30.0)
	draw_circle(fighter.position, Match.PLAYER_RADIUS + 6, Color(color, 0.2))
	draw_circle(
		fighter.position, Match.PLAYER_RADIUS, color.darkened(0.45) if fighter.stun_left > 0.0 else color
	)
	if fighter.id == game.my_id:
		draw_arc(fighter.position, Match.PLAYER_RADIUS + 5, 0, TAU, 40, _TEXT, 2.5, true)
		if fighter.dash_wait > 0.0:
			draw_arc(
				fighter.position, Match.PLAYER_RADIUS + 11, -PI / 2,
				-PI / 2 + TAU * (1.0 - fighter.dash_wait / Match._DASH_COOLDOWN), 40,
				Color(_TEXT, 0.6), 2.0, true
			)
	draw_string(
		_font, fighter.position + Vector2(-100, -Match.PLAYER_RADIUS - 12), fighter.name,
		HORIZONTAL_ALIGNMENT_CENTER, 200, 18, _TEXT
	)
	if rules.mode == Match.Mode.KNOCKOUT:
		for life in fighter.lives:
			var offset := (life - (fighter.lives - 1) / 2.0) * 14.0
			draw_circle(fighter.position + Vector2(offset, Match.PLAYER_RADIUS + 14), 4.0, _TEXT)


func _draw_score(rules: Match) -> void:
	var clock := "%d:%02d" % [int(rules.time_left) / 60, int(rules.time_left) % 60]
	var mode_name := Match.MODE_NAMES[rules.mode]
	var title := "%s · %s · %s" % [mode_name, rules.arena.name, clock]
	if rules.phase == Match.Phase.WAITING:
		title = "%s · %s · Waiting for players" % [mode_name, rules.arena.name]
	draw_string(_font, Vector2(0, -20), title, HORIZONTAL_ALIGNMENT_LEFT, -1, 26, _TEXT)
	var ranking := rules.ranking()
	var scores: Array = []
	if rules.mode == Match.Mode.TEAM_RUSH:
		for team in Match.TEAM_NAMES.size():
			scores.append([
				"%s %d" % [Match.TEAM_NAMES[team], int(rules.team_scores[team])], TEAM_COLORS[team]
			])
	else:
		for fighter in ranking:
			var points := (
				"out" if fighter.out
				else "x%d" % fighter.lives if rules.mode == Match.Mode.KNOCKOUT
				else str(int(fighter.score))
			)
			scores.append(["%s %s" % [fighter.name.left(10), points], _fighter_color(rules, fighter)])
	var right := Arena.SIZE.x
	for index in range(scores.size() - 1, -1, -1):
		var text: String = scores[index][0]
		right -= _font.get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, 20).x + 18
		draw_string(_font, Vector2(right, -20), text, HORIZONTAL_ALIGNMENT_LEFT, -1, 20, scores[index][1])
	if rules.phase == Match.Phase.RESULTS and not ranking.is_empty():
		var box := Rect2(Arena.SIZE / 2 - Vector2(320, 90), Vector2(640, 180))
		draw_rect(box, Color(_FLOOR, 0.94))
		draw_rect(box, _WALL_EDGE, false, 2.0)
		var team := rules.winning_team()
		var winner_color := (
			_color_of(rules, ranking[0].id) if rules.mode != Match.Mode.TEAM_RUSH
			else _TEXT if team == -1 else TEAM_COLORS[team]
		)
		draw_string(
			_font, box.position + Vector2(0, 80), rules.winner_text(),
			HORIZONTAL_ALIGNMENT_CENTER, box.size.x, 48, winner_color
		)
		draw_string(
			_font, box.position + Vector2(0, 135), "Next round in %d" % ceili(rules.time_left),
			HORIZONTAL_ALIGNMENT_CENTER, box.size.x, 24, _MUTED
		)
