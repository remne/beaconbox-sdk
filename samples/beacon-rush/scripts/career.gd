class_name Career
extends RefCounted
## What the player achieved over time.

signal changed

var rounds := 0
var wins := 0
var best := 0


## A round ended for the player.
func add_round(won: bool, score: int) -> void:
	rounds += 1
	wins += 1 if won else 0
	best = maxi(best, score)
	changed.emit()


## The contents of a save.
func bytes() -> PackedByteArray:
	return JSON.stringify({"rounds": rounds, "wins": wins, "best": best}).to_utf8_buffer()


## Adds a save to what happened while it was read. Anything that is not a
## save counts as none.
func take(save: PackedByteArray) -> void:
	var json := JSON.new()
	if json.parse(save.get_string_from_utf8()) != OK or json.data is not Dictionary:
		return
	rounds += _number(json.data, "rounds")
	wins += _number(json.data, "wins")
	best = maxi(best, _number(json.data, "best"))
	changed.emit()


func _number(save: Dictionary, key: String) -> int:
	var value: Variant = save.get(key)
	return maxi(int(value), 0) if value is float or value is int else 0
