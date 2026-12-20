class_name Arena
extends RefCounted
## A map: its walls, beacons and spawn points, and the way around the walls.

const SIZE := Vector2(1600, 900)
const BEACON_RADIUS := 80.0
const _CELL := 25.0
const _MAPS: Array[String] = ["Harbor", "Foundry"]

var name: String
var walls: Array[Rect2] = []
var beacons: Array[Vector2] = []
var spawns: Array[Vector2] = []

var _grid := AStarGrid2D.new()


static func names() -> Array[String]:
	return _MAPS


## The map after [param map_name], round and round.
static func after(map_name: String) -> String:
	return _MAPS[(_MAPS.find(map_name) + 1) % _MAPS.size()]


func _init(map_name: String) -> void:
	name = map_name if map_name in _MAPS else _MAPS[0]
	if name == "Foundry":
		_foundry()
	else:
		_harbor()
	for corner: Vector2 in [Vector2(90, 90), Vector2(800, 80)]:
		for spawn: Vector2 in [corner, SIZE - corner]:
			spawns.append(spawn)
	for side: Vector2 in [Vector2(90, 810), Vector2(90, 450)]:
		for spawn: Vector2 in [side, SIZE - side]:
			spawns.append(spawn)
	_build_grid()


## Piers around an open middle.
func _harbor() -> void:
	beacons = [
		Vector2(800, 450), Vector2(330, 250), Vector2(1270, 650),
		Vector2(330, 650), Vector2(1270, 250),
	]
	walls = [
		Rect2(560, 180, 40, 220), Rect2(1000, 500, 40, 220),
		Rect2(560, 500, 40, 220), Rect2(1000, 180, 40, 220),
		Rect2(720, 250, 160, 40), Rect2(720, 610, 160, 40),
	]


## Machine blocks with narrow lanes.
func _foundry() -> void:
	beacons = [
		Vector2(800, 200), Vector2(800, 700), Vector2(250, 450), Vector2(1350, 450),
	]
	walls = [
		Rect2(700, 370, 200, 160),
		Rect2(400, 200, 120, 120), Rect2(1080, 200, 120, 120),
		Rect2(400, 580, 120, 120), Rect2(1080, 580, 120, 120),
	]


## Where a player of [param radius] ends up who wants to stand at
## [param point].
func push_out(point: Vector2, radius: float) -> Vector2:
	for wall in walls:
		var nearest := point.clamp(wall.position, wall.end)
		var away := point - nearest
		if away == Vector2.ZERO:
			# Inside the wall: out through the nearest side.
			var sides: Array[Vector2] = [
				Vector2(wall.position.x - radius, point.y), Vector2(wall.end.x + radius, point.y),
				Vector2(point.x, wall.position.y - radius), Vector2(point.x, wall.end.y + radius),
			]
			sides.sort_custom(
				func(a: Vector2, b: Vector2) -> bool:
					return a.distance_squared_to(point) < b.distance_squared_to(point)
			)
			point = sides[0]
		elif away.length() < radius:
			point = nearest + away.normalized() * radius
	return point.clamp(Vector2(radius, radius), SIZE - Vector2(radius, radius))


## The next point to walk to on the way from [param from] to [param to].
func next_step(from: Vector2, to: Vector2) -> Vector2:
	var path := _grid.get_point_path(_free_cell(from), _free_cell(to), true)
	if path.size() < 3:
		return to
	return path[2] + Vector2(_CELL, _CELL) / 2


func _build_grid() -> void:
	_grid.region = Rect2i(Vector2i.ZERO, Vector2i(SIZE / _CELL))
	_grid.cell_size = Vector2(_CELL, _CELL)
	_grid.diagonal_mode = AStarGrid2D.DIAGONAL_MODE_ONLY_IF_NO_OBSTACLES
	_grid.update()
	for wall in walls:
		# A player is wider than a cell, so cells next to a wall are closed.
		var closed := wall.grow(Match.PLAYER_RADIUS)
		for x in range(_grid.region.size.x):
			for y in range(_grid.region.size.y):
				var middle := Vector2(x + 0.5, y + 0.5) * _CELL
				if closed.has_point(middle):
					_grid.set_point_solid(Vector2i(x, y))


## The open cell nearest to [param point].
func _free_cell(point: Vector2) -> Vector2i:
	var last := _grid.region.size - Vector2i.ONE
	var cell := Vector2i(point / _CELL).clamp(Vector2i.ZERO, last)
	for reach in range(4):
		for x in range(-reach, reach + 1):
			for y in range(-reach, reach + 1):
				var near := (cell + Vector2i(x, y)).clamp(Vector2i.ZERO, last)
				if not _grid.is_point_solid(near):
					return near
	return cell
