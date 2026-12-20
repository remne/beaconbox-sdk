extends Node
## The autoload [code]BeaconBoxSession[/code]: hosts and joins games over
## Godot's own networking, with BeaconBox tickets checked before a player
## counts as connected.
##
## A peer that is not verified never triggers
## [signal MultiplayerAPI.peer_connected], so the rest of the game needs no
## checks of its own.

## This player is on the server.
signal joined
## Joining failed; [param message] is for the player.
signal join_failed(message: String)
## The connection to the server ended.
signal left
## On the server: a verified player is here.
signal player_joined(peer_id: int, user_id: String, gamer_tag: String)
## On the server: a player is gone.
signal player_left(peer_id: int, user_id: String)

## A ticket check may need BeaconBox's newest keys first.
const AUTH_TIMEOUT_SECONDS := 15.0
const MAX_GREETING_BYTES := 8192
## A refused player gets this long to receive the reason.
const REFUSAL_SECONDS := 1.0

## Peers on the server, by peer ID: [code]user_id[/code] and
## [code]gamer_tag[/code].
var players: Dictionary[int, Dictionary] = {}

var _hosting := false
var _verified := true
var _password := ""
var _max_players := 0
## Ticket checks under way: request number to peer ID.
var _checks: Dictionary[int, int] = {}
var _ticket_request := 0
var _greeting := {}
var _target := ""
var _refusal := ""


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	BeaconBox.ticket_ready.connect(_on_ticket_ready)
	BeaconBox.request_failed.connect(_on_request_failed)
	BeaconBox.player_verified.connect(_on_player_verified)
	BeaconBox.player_rejected.connect(_on_player_rejected)
	BeaconBox.player_refused.connect(_on_player_refused)
	multiplayer.peer_authenticating.connect(_on_peer_authenticating)
	multiplayer.peer_authentication_failed.connect(_on_peer_authentication_failed)
	multiplayer.peer_connected.connect(_on_peer_connected)
	multiplayer.peer_disconnected.connect(_on_peer_disconnected)
	multiplayer.connected_to_server.connect(joined.emit)
	multiplayer.connection_failed.connect(_on_connection_failed)
	multiplayer.server_disconnected.connect(_on_server_disconnected)


## Opens a dedicated server and registers it with BeaconBox. The server key
## comes from the environment variable [code]BEACONBOX_SERVER_KEY[/code].
## [param registration] needs [code]name[/code], [code]region[/code],
## [code]game_port[/code], [code]query_port[/code], [code]map[/code],
## [code]mode[/code], [code]max_players[/code] and [code]net_version[/code].
## Returns what is wrong, or an empty text.
func host(registration: Dictionary, password := "") -> String:
	var problem := _listen(registration.game_port, registration.max_players, password)
	if problem.is_empty():
		var details := registration.duplicate()
		details.password_protected = not password.is_empty()
		problem = BeaconBox.start_server(details)
		if not problem.is_empty():
			leave()
	return problem


## Opens a server that is not registered and believes every player's name.
## For development: only this machine can reach it.
func host_unverified(port: int, max_players: int, password := "") -> String:
	var problem := _listen(port, max_players, password, "127.0.0.1")
	_verified = false
	return problem


## Joins the server at [param address] ([code]host:port[/code]), with
## [param server_id] from the server list if it is known.
func join(address: String, server_id := "", password := "") -> void:
	leave()
	_target = address
	_greeting = {"password": password}
	_ticket_request = BeaconBox.get_ticket(server_id)
	if _ticket_request == 0:
		# Without BeaconBox only an unverified server lets this player in.
		_connect_to_target()


## Ends hosting or playing.
func leave() -> void:
	if _hosting:
		BeaconBox.stop_server()
	if multiplayer.multiplayer_peer != null:
		multiplayer.multiplayer_peer.close()
	multiplayer.multiplayer_peer = null
	multiplayer.auth_callback = Callable()
	players.clear()
	_checks.clear()
	_hosting = false
	_verified = true
	_ticket_request = 0
	_target = ""
	_refusal = ""


func _listen(port: int, max_players: int, password: String, address := "*") -> String:
	leave()
	var peer := ENetMultiplayerPeer.new()
	peer.set_bind_ip(address)
	# One more than fit, so a full server can say that it is full.
	var error := peer.create_server(port, max_players + 1)
	if error != OK:
		return "port %d cannot be opened: %s" % [port, error_string(error)]
	_hosting = true
	_password = password
	_max_players = max_players
	_start(peer)
	return ""


func _start(peer: MultiplayerPeer) -> void:
	multiplayer.auth_timeout = AUTH_TIMEOUT_SECONDS
	multiplayer.auth_callback = _on_auth_data
	multiplayer.multiplayer_peer = peer


func _connect_to_target() -> void:
	var colon := _target.rfind(":")
	var port := _target.substr(colon + 1).to_int()
	if colon <= 0 or port <= 0 or port > 65535:
		_fail("The server's address is not valid.")
		return
	var host_name := _target.substr(0, colon).trim_prefix("[").trim_suffix("]")
	var peer := ENetMultiplayerPeer.new()
	if peer.create_client(host_name, port) != OK:
		_fail("The server cannot be reached.")
		return
	_start(peer)


func _fail(message: String) -> void:
	leave()
	join_failed.emit(message)


# The player's side.


func _on_ticket_ready(request: int, ticket: String) -> void:
	if request == _ticket_request and request != 0:
		_ticket_request = 0
		_greeting.ticket = ticket
		_connect_to_target()


func _on_request_failed(request: int, _code: int, message: String) -> void:
	if request == _ticket_request and request != 0:
		_fail(message)


func _on_peer_authenticating(peer_id: int) -> void:
	if _hosting:
		return
	_greeting.name = BeaconBox.get_user().get("gamer_tag", "Player")
	multiplayer.send_auth(peer_id, JSON.stringify(_greeting).to_utf8_buffer())
	multiplayer.complete_auth(peer_id)


func _on_connection_failed() -> void:
	_fail("The server did not answer." if _refusal.is_empty() else _refusal)


func _on_server_disconnected() -> void:
	var refusal := _refusal
	var was_in := refusal.is_empty()
	leave()
	if was_in:
		left.emit()
	else:
		join_failed.emit(refusal)


# The server's side.


func _on_auth_data(peer_id: int, data: PackedByteArray) -> void:
	if not _hosting:
		# The only thing a server says before it lets someone in.
		_refusal = data.get_string_from_utf8()
		return
	var greeting: Variant = null
	if data.size() <= MAX_GREETING_BYTES:
		greeting = JSON.parse_string(data.get_string_from_utf8())
	if greeting is not Dictionary or _checks.values().has(peer_id):
		_refuse(peer_id, "The server did not understand the game.")
	elif not _password.is_empty() and str(greeting.get("password", "")) != _password:
		_refuse(peer_id, "The password is wrong.")
	elif players.size() >= _max_players:
		_refuse(peer_id, "The server is full.")
	elif _verified:
		_checks[BeaconBox.player_joined(str(greeting.get("ticket", "")))] = peer_id
	else:
		_admit(peer_id, "unverified-%d" % peer_id, str(greeting.get("name", "Player")).left(32))


func _on_player_verified(request: int, user_id: String, gamer_tag: String) -> void:
	var peer_id: int = _checks.get(request, 0)
	_checks.erase(request)
	if peer_id not in multiplayer.get_authenticating_peers():
		# They gave up while the ticket was checked.
		_report_left(user_id)
		return
	if players.size() >= _max_players:
		_refuse(peer_id, "The server is full.")
		_report_left(user_id)
		return
	_admit(peer_id, user_id, gamer_tag)


func _on_player_rejected(request: int, message: String) -> void:
	var peer_id: int = _checks.get(request, 0)
	_checks.erase(request)
	if peer_id in multiplayer.get_authenticating_peers():
		_refuse(peer_id, "Your BeaconBox ticket was not accepted: %s." % message)


func _on_player_refused(user_id: String) -> void:
	for peer_id: int in players.keys():
		if players[peer_id].user_id == user_id:
			multiplayer.multiplayer_peer.disconnect_peer(peer_id)


func _admit(peer_id: int, user_id: String, gamer_tag: String) -> void:
	for other: int in players.keys():
		if players[other].user_id == user_id:
			# The same player again, for example after a crash.
			multiplayer.multiplayer_peer.disconnect_peer(other)
			players.erase(other)
			player_left.emit(other, user_id)
	players[peer_id] = {"user_id": user_id, "gamer_tag": gamer_tag}
	multiplayer.complete_auth(peer_id)


func _refuse(peer_id: int, message: String) -> void:
	multiplayer.send_auth(peer_id, message.to_utf8_buffer())
	await get_tree().create_timer(REFUSAL_SECONDS).timeout
	if _hosting and peer_id in multiplayer.get_authenticating_peers():
		multiplayer.disconnect_peer(peer_id)


func _on_peer_authentication_failed(peer_id: int) -> void:
	if _hosting:
		_forget(peer_id)


func _on_peer_connected(peer_id: int) -> void:
	if _hosting and players.has(peer_id):
		player_joined.emit(peer_id, players[peer_id].user_id, players[peer_id].gamer_tag)


func _on_peer_disconnected(peer_id: int) -> void:
	if _hosting:
		_forget(peer_id)


func _forget(peer_id: int) -> void:
	if not players.has(peer_id):
		return
	var user_id: String = players[peer_id].user_id
	players.erase(peer_id)
	_report_left(user_id)
	player_left.emit(peer_id, user_id)


## Tells BeaconBox, unless the player is here on another connection.
func _report_left(user_id: String) -> void:
	for player: Dictionary in players.values():
		if player.user_id == user_id:
			return
	BeaconBox.player_left(user_id)
