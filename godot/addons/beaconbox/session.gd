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
## BeaconBox did not start the match of [method host_lobby_match], for
## example because the game allows no listen servers: hosting has stopped,
## and nobody was sent here. [param message] is for the player.
signal lobby_match_failed(message: String)

## A ticket check may need BeaconBox's newest keys first.
const AUTH_TIMEOUT_SECONDS := 15.0
const MAX_GREETING_BYTES := 8192
## A refused player gets this long to receive the reason.
const REFUSAL_SECONDS := 1.0
## The code of [signal BeaconBox.request_failed] when BeaconBox is out of
## reach.
const OFFLINE := 8

## Peers on the server, by peer ID: [code]user_id[/code],
## [code]gamer_tag[/code] and [code]verified[/code].
var players: Dictionary[int, Dictionary] = {}

## LAN play without the internet: the server lets players on its local
## network in without a ticket, marked unverified, and a player whose
## BeaconBox is offline joins without one. Off by default; set it before
## hosting. Nothing proves who such players are: they are never admins,
## and their progress is not reported by the server.
var allow_unverified_lan := false:
	set(value):
		allow_unverified_lan = value
		if _hosting:
			BeaconBox.allow_unverified_lan(value)

var _hosting := false
## This player's game is the server, for friends (a listen server).
var _for_friends := false
var _port := 0
var _in_match := false
var _verified := true
var _password := ""
var _max_players := 0
## Ticket checks under way: request number to peer ID.
var _checks: Dictionary[int, int] = {}
## A listen server also asks the host's BeaconBox, which knows bans:
## request number to peer ID.
var _online_checks: Dictionary[int, int] = {}
## The tickets being checked, by peer ID.
var _tickets: Dictionary[int, String] = {}
## The players whose ticket BeaconBox checks online, by peer ID.
var _pending: Dictionary[int, Dictionary] = {}
var _ticket_request := 0
var _lobby_match_request := 0
var _greeting := {}
var _target := ""
var _refusal := ""


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	BeaconBox.ticket_ready.connect(_on_ticket_ready)
	BeaconBox.request_failed.connect(_on_request_failed)
	BeaconBox.lobby_ready.connect(_on_lobby_ready)
	BeaconBox.player_verified.connect(_on_player_verified)
	BeaconBox.player_rejected.connect(_on_player_rejected)
	BeaconBox.player_refused.connect(_on_player_refused)
	BeaconBox.ticket_verified.connect(_on_ticket_verified)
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
		else:
			BeaconBox.allow_unverified_lan(allow_unverified_lan)
	return problem


## Opens a dedicated server outside BeaconBox's list, without a key: friends
## join it through the Join button of players on it, whose games call
## [code]set_joinable[/code]. Tickets are checked with BeaconBox's public keys.
## [param game_id] is the game's ID from Publishing Studio;
## [param registration] is as for [method host]. Returns what is wrong, or an
## empty text.
func host_unlisted(registration: Dictionary, game_id: String, password := "") -> String:
	var problem := _listen(registration.game_port, registration.max_players, password)
	if problem.is_empty():
		var details := registration.duplicate()
		details.password_protected = not password.is_empty()
		problem = BeaconBox.start_unlisted_server(game_id, details)
		if not problem.is_empty():
			leave()
		else:
			BeaconBox.allow_unverified_lan(allow_unverified_lan)
	return problem


## This player's game hosts, and friends join through BeaconBox's Join
## button. The player plays on, and is an admin. Players reach the game on
## [param port] and ping it on the next port: both must be open to the
## internet, forwarded in the router. [param details] may add
## [code]map[/code] and [code]mode[/code]. Needs the game's setting
## "Players can host in the game". Returns what is wrong, or an empty text.
func host_for_friends(port: int, max_players: int, password := "", details := {}) -> String:
	if BeaconBox.get_game_id().is_empty():
		return "hosting needs the game to be started by BeaconBox"
	var problem := _listen(port, max_players, password)
	if not problem.is_empty():
		return problem
	var registration := {
		"name": BeaconBox.get_user().get("gamer_tag", "Player"), "region": "",
		"game_port": port, "query_port": port + 1, "map": "", "mode": "",
		"max_players": max_players + 1, "net_version": "1",
		"password_protected": not password.is_empty(),
	}
	registration.merge(details, true)
	problem = BeaconBox.start_unlisted_server(BeaconBox.get_game_id(), registration)
	if not problem.is_empty():
		leave()
		return problem
	_for_friends = true
	_port = port
	BeaconBox.allow_unverified_lan(allow_unverified_lan)
	BeaconBox.add_admin(BeaconBox.get_user().get("user_id", ""))
	_show_hosting()
	return ""


## The owner of a lobby hosts its match, as with [method host_for_friends],
## and every member gets [signal BeaconBox.lobby_match_started] with the
## address to [method join]. The lobby is the way in, so friends find the
## game through it. Returns what is wrong, or an empty text. When BeaconBox
## refuses the match afterwards, [signal lobby_match_failed] follows.
func host_lobby_match(port: int, max_players: int, password := "", details := {}, joinable_in_match := false) -> String:
	if BeaconBox.get_lobby().is_empty():
		return "the player is in no lobby"
	var problem := host_for_friends(port, max_players, password, details)
	if problem.is_empty():
		_lobby_match_request = BeaconBox.host_lobby_match(
			port, BeaconBox.server_query_port(), joinable_in_match
		)
	return problem


## A match runs that nobody can join now, or it ended: friends see Join
## greyed out with "Match in progress". For a game hosted with
## [method host_for_friends]; on other servers each player's game calls
## [code]set_joinable[/code].
func set_in_match(in_match: bool) -> void:
	_in_match = in_match
	_show_hosting()


## Whether the player of [param peer_id] may manage the server: kick players,
## change the map. The host of [method host_for_friends] always may.
func is_admin(peer_id: int) -> bool:
	if _for_friends and peer_id == multiplayer.get_unique_id():
		return true
	return players.has(peer_id) and BeaconBox.is_admin(players[peer_id].user_id)


## Whether the player of [param peer_id] showed a good ticket. Players let in
## for LAN play without the internet ([member allow_unverified_lan]) did not.
func is_verified(peer_id: int) -> bool:
	return players.has(peer_id) and players[peer_id].get("verified", false)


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
	if _for_friends:
		BeaconBox.clear_joinable()
	if multiplayer.multiplayer_peer != null:
		multiplayer.multiplayer_peer.close()
	multiplayer.multiplayer_peer = null
	multiplayer.auth_callback = Callable()
	players.clear()
	_checks.clear()
	_online_checks.clear()
	_tickets.clear()
	_pending.clear()
	_lobby_match_request = 0
	_hosting = false
	_for_friends = false
	_in_match = false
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


func _on_request_failed(request: int, code: int, message: String) -> void:
	if request == _ticket_request and request != 0:
		_ticket_request = 0
		var user := BeaconBox.get_user()
		if code == OFFLINE and allow_unverified_lan and not user.is_empty():
			# No ticket without the internet: a server on the local network
			# may let this player in unverified.
			_greeting.user_id = user.user_id
			_greeting.name = user.gamer_tag
			_connect_to_target()
		else:
			_fail(message)
	elif request == _lobby_match_request and request != 0:
		_lobby_match_request = 0
		leave()
		lobby_match_failed.emit(message)
	elif _online_checks.has(request):
		var peer_id: int = _online_checks[request]
		_online_checks.erase(request)
		var player: Dictionary = _pending.get(peer_id, {})
		_pending.erase(peer_id)
		if peer_id in multiplayer.get_authenticating_peers():
			_refuse(peer_id, "Your BeaconBox ticket was not accepted: %s." % message)
		if not player.is_empty():
			_report_left(player.user_id)


func _on_lobby_ready(request: int, _lobby: Dictionary) -> void:
	if request == _lobby_match_request:
		_lobby_match_request = 0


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
	elif _verified and str(greeting.get("ticket", "")).is_empty() and greeting.has("user_id"):
		_admit_unverified(peer_id, greeting)
	elif _verified:
		var ticket := str(greeting.get("ticket", ""))
		_tickets[peer_id] = ticket
		_checks[BeaconBox.player_joined(ticket)] = peer_id
	else:
		_admit(peer_id, "unverified-%d" % peer_id, str(greeting.get("name", "Player")).left(32), false)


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
	if _for_friends:
		_pending[peer_id] = {"user_id": user_id, "gamer_tag": gamer_tag}
		_online_checks[BeaconBox.verify_ticket(_tickets.get(peer_id, ""))] = peer_id
		return
	_admit(peer_id, user_id, gamer_tag)


func _on_ticket_verified(request: int, _verdict: Dictionary) -> void:
	var peer_id: int = _online_checks.get(request, 0)
	if peer_id == 0:
		return
	_online_checks.erase(request)
	var player: Dictionary = _pending.get(peer_id, {})
	_pending.erase(peer_id)
	if peer_id not in multiplayer.get_authenticating_peers():
		if not player.is_empty():
			_report_left(player.user_id)
		return
	_admit(peer_id, player.user_id, player.gamer_tag)


func _on_player_rejected(request: int, message: String) -> void:
	var peer_id: int = _checks.get(request, 0)
	_checks.erase(request)
	if peer_id in multiplayer.get_authenticating_peers():
		_refuse(peer_id, "Your BeaconBox ticket was not accepted: %s." % message)


func _on_player_refused(user_id: String) -> void:
	for peer_id: int in players.keys():
		if players[peer_id].user_id == user_id:
			multiplayer.multiplayer_peer.disconnect_peer(peer_id)


## A player without a ticket, for LAN play without the internet: the SDK
## lets them in only if the game allows it and they are on the local network.
func _admit_unverified(peer_id: int, greeting: Dictionary) -> void:
	var user_id := str(greeting.user_id)
	var gamer_tag := str(greeting.get("name", ""))
	var enet := multiplayer.multiplayer_peer as ENetMultiplayerPeer
	var address := enet.get_peer(peer_id).get_remote_address() if enet != null else ""
	var problem := BeaconBox.player_joined_unverified(user_id, gamer_tag, address)
	if not problem.is_empty():
		_refuse(peer_id, "This server needs a BeaconBox ticket: %s." % problem)
		return
	_admit(peer_id, user_id, gamer_tag, false)


func _admit(peer_id: int, user_id: String, gamer_tag: String, verified := true) -> void:
	for other: int in players.keys():
		if players[other].user_id == user_id:
			# The same player again, for example after a crash.
			multiplayer.multiplayer_peer.disconnect_peer(other)
			players.erase(other)
			player_left.emit(other, user_id)
	players[peer_id] = {"user_id": user_id, "gamer_tag": gamer_tag, "verified": verified}
	_tickets.erase(peer_id)
	multiplayer.complete_auth(peer_id)
	_show_hosting()


func _refuse(peer_id: int, message: String) -> void:
	multiplayer.send_auth(peer_id, message.to_utf8_buffer())
	await get_tree().create_timer(REFUSAL_SECONDS).timeout
	if _hosting and peer_id in multiplayer.get_authenticating_peers():
		multiplayer.disconnect_peer(peer_id)


func _on_peer_authentication_failed(peer_id: int) -> void:
	if _hosting:
		_tickets.erase(peer_id)
		_pending.erase(peer_id)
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
	_show_hosting()


## Tells the host's friends how many play, for a listen server.
func _show_hosting() -> void:
	# In a lobby, the lobby is the way in.
	if not _for_friends or not BeaconBox.get_lobby().is_empty():
		return
	var playing := players.size() + 1
	BeaconBox.host_game(_port, BeaconBox.server_query_port(), playing,
			maxi(playing, _max_players + 1), not _password.is_empty(), _in_match)


## Tells BeaconBox, unless the player is here on another connection.
func _report_left(user_id: String) -> void:
	for player: Dictionary in players.values():
		if player.user_id == user_id:
			return
	BeaconBox.player_left(user_id)
