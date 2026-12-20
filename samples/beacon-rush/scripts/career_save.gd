class_name CareerSave
extends Node
## Keeps the [Career] as a cloud save, so it follows the player to their next
## PC. Without BeaconBox it stays in a file on this one.

const _FILE := "career.json"
const _LOCAL_FILE := "user://career.json"
## `BB_ERROR_NOT_FOUND`: the player has no save yet.
const _NOT_FOUND := 10

var career := Career.new()

var _reading := 0
## A save that could not be read is never replaced with a new one.
var _writable := false


func _ready() -> void:
	BeaconBox.cloud_file_read.connect(_on_read)
	BeaconBox.request_failed.connect(_on_failed)
	_reading = BeaconBox.cloud_read(_FILE)
	if _reading == 0:
		_writable = true
		if FileAccess.file_exists(_LOCAL_FILE):
			career.take(FileAccess.get_file_as_bytes(_LOCAL_FILE))


## A round ended for the player.
func add_round(won: bool, score: int) -> void:
	career.add_round(won, score)
	if not _writable:
		return
	if _reading != 0:
		BeaconBox.cloud_write(_FILE, career.bytes())
		return
	var file := FileAccess.open(_LOCAL_FILE, FileAccess.WRITE)
	if file != null:
		file.store_buffer(career.bytes())


func _on_read(request: int, save: PackedByteArray) -> void:
	if request == _reading:
		_writable = true
		career.take(save)


func _on_failed(request: int, code: int, _message: String) -> void:
	if request == _reading:
		_writable = code == _NOT_FOUND
