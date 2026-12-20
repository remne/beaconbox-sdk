@tool
extends EditorPlugin


func _enable_plugin() -> void:
	add_autoload_singleton("BeaconBox", "res://addons/beaconbox/beacon_box.gd")
	add_autoload_singleton("BeaconBoxSession", "res://addons/beaconbox/session.gd")


func _disable_plugin() -> void:
	remove_autoload_singleton("BeaconBoxSession")
	remove_autoload_singleton("BeaconBox")
