class_name ServerOptions
extends RefCounted
## How a dedicated server is set up: from the command line after `--`, such
## as `-- --server --name="EU #1"`, or from environment variables, such as
## BEACONRUSH_NAME. The command line wins.
##
## The server key is only read from BEACONBOX_SERVER_KEY, and the password
## belongs in BEACONRUSH_PASSWORD: other programs can see a command line.
## Without a key, --unlisted runs the server outside BeaconBox's list. The
## SDK reads --admins= (BeaconBox user IDs) itself.

## Players can only play on servers with the same value.
const NET_VERSION := "1"

const _DEFAULTS := {
	"name": "Beacon Rush",
	"region": "local",
	"address": "",
	"port": "7777",
	"query-port": "7778",
	"map": "Harbor",
	"mode": "Rush",
	"max-players": "8",
	"bots": "0",
	"password": "",
	"game-id": "",
}

var values := _DEFAULTS.duplicate()
## Only for this machine, without BeaconBox.
var unverified := false
## Outside BeaconBox's list, without a key: players' friends join it.
var unlisted := false


static func is_server(arguments: PackedStringArray) -> bool:
	return "--server" in arguments or OS.has_feature("dedicated_server")


## Fills [member values]. Returns what is wrong, or an empty text.
func read(arguments: PackedStringArray) -> String:
	for option: String in _DEFAULTS:
		var variable := "BEACONRUSH_" + option.to_upper().replace("-", "_")
		if OS.has_environment(variable):
			values[option] = OS.get_environment(variable)
	for argument in arguments:
		if argument == "--server":
			continue
		if argument == "--unverified":
			unverified = true
			continue
		if argument == "--unlisted":
			unlisted = true
			continue
		if argument.begins_with("--admins="):
			continue
		var parts := argument.trim_prefix("--").split("=", true, 1)
		if parts.size() != 2 or not _DEFAULTS.has(parts[0]):
			return "unknown option %s" % parts[0]
		values[parts[0]] = parts[1]
	return _check()


func number(option: String) -> int:
	return str(values[option]).to_int()


## What BeaconBox is told about the server.
func registration() -> Dictionary:
	var details := {
		"name": values.name,
		"region": values.region,
		"game_port": number("port"),
		"query_port": number("query-port"),
		"map": values.map,
		"mode": values.mode,
		"max_players": number("max-players"),
		"net_version": NET_VERSION,
	}
	if values.address != "":
		details.address = values.address
	return details


func _check() -> String:
	for option: String in ["port", "query-port"]:
		if not str(values[option]).is_valid_int() or number(option) < 1 or number(option) > 65535:
			return "--%s must be a port number" % option
	if number("port") == number("query-port"):
		return "--port and --query-port must differ"
	if number("max-players") < Match.MIN_PLAYERS or number("max-players") > Match.MAX_PLAYERS:
		return "--max-players must be %d to %d" % [Match.MIN_PLAYERS, Match.MAX_PLAYERS]
	if Match.mode_named(values.mode) == -1:
		return "--mode must be one of %s" % ", ".join(Match.MODE_NAMES)
	if values.map not in Arena.names():
		return "--map must be one of %s" % ", ".join(Arena.names())
	if unlisted and str(values["game-id"]).is_empty():
		return "--unlisted needs --game-id, the game's ID from Publishing Studio"
	return ""
