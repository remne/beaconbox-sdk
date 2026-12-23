class_name Bot
extends RefCounted
## Plays for a fighter: goes for the nearest beacon its side does not own,
## and dashes into whoever of another side stands in its way.

const NAMES: Array[String] = ["Ember", "Flint", "Gale", "Juniper", "Onyx", "Sable", "Wren", "Zephyr"]

const _DASH_REACH := 130.0
## Not every chance is taken, or bots would be no fun.
const _DASH_CHANCE := 0.04

var _id: int


func _init(id: int) -> void:
	_id = id


func think(game: Match) -> void:
	var me: Match.Fighter = game.fighters.get(_id)
	if me == null or me.out:
		return
	var goal := _goal(game, me)
	var move := (game.arena.next_step(me.position, goal) - me.position).limit_length(1.0)
	var dash := false
	for other: Match.Fighter in game.fighters.values():
		var gap := other.position - me.position
		var foe := not other.out and not game.same_side(me, other)
		if foe and gap.length() < _DASH_REACH and randf() < _DASH_CHANCE:
			move = gap.normalized()
			dash = true
	game.set_input(_id, move, dash)


func _goal(game: Match, me: Match.Fighter) -> Vector2:
	var best := me.position
	var best_cost := INF
	for beacon in game.beacons:
		var cost := me.position.distance_to(beacon.position)
		var owner: Match.Fighter = game.fighters.get(beacon.owner)
		if owner != null and game.same_side(owner, me):
			cost += 2000.0
		for other: Match.Fighter in game.fighters.values():
			# Crowded beacons are for others.
			var near := other.position.distance_to(beacon.position) < Arena.BEACON_RADIUS
			if other.id != _id and not other.out and near:
				cost += 250.0
		if cost < best_cost:
			best_cost = cost
			best = beacon.position
	return best
