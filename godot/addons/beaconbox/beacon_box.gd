extends BeaconBoxNode
## The autoload [code]BeaconBox[/code]: who plays, friends, servers, tickets.
##
## It connects by itself when BeaconBox started the game. In a run from the
## editor it answers with made-up data.


func _ready() -> void:
	if DisplayServer.get_name() == "headless" and not OS.has_environment("BEACONBOX_IPC"):
		# A dedicated server has no player.
		if not OS.has_environment("BEACONBOX_SDK_MOCK"):
			return
	connect_client(OS.has_feature("editor"))
