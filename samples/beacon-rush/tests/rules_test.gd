extends SceneTree
## Checks of the rules, without a window or a server:
## `godot --headless --path . -s res://tests/rules_test.gd` runs them.

const STEP := 1.0 / 60.0

var _failed := 0
var _passed := 0


func _initialize() -> void:
	seed(7)
	_maps_are_playable()
	_round_needs_two_players()
	_lone_player_claims_and_scores()
	_two_players_contest()
	_dash_knocks_back()
	_leaving_frees_beacons()
	_round_ends_on_the_next_map()
	_snapshot_round_trip()
	_bots_play_a_round()
	_teams_are_even()
	_team_mates_claim_together()
	_team_rush_scores_for_the_team()
	_knockout_takes_lives()
	_last_one_standing_wins()
	_modes_survive_the_network()
	_lobby_values()
	_server_options()
	_rounds_are_reported()
	_career_adds_up()
	print("%d passed, %d failed" % [_passed, _failed])
	quit(1 if _failed > 0 else 0)


func _check(what: String, good: bool) -> void:
	if good:
		_passed += 1
	else:
		_failed += 1
		printerr("FAILED: %s" % what)


func _run(game: Match, seconds: float) -> void:
	for tick in ceili(seconds / STEP):
		game.step(STEP)


## A running round with two players, far away from every beacon.
func _round() -> Match:
	var game := Match.new("Harbor")
	game.add_fighter(1, "Ada")
	game.add_fighter(2, "Bo")
	game.step(STEP)
	return game


func _maps_are_playable() -> void:
	for map in Arena.names():
		var arena := Arena.new(map)
		_check("%s has room for everyone" % map, arena.spawns.size() >= Match.MAX_PLAYERS)
		for spawn in arena.spawns:
			_check(
				"%s: spawn %s is free" % [map, spawn],
				arena.push_out(spawn, Match.PLAYER_RADIUS).is_equal_approx(spawn)
			)
			for beacon in arena.beacons:
				_check("%s: no spawn on a beacon" % map, spawn.distance_to(beacon) > Arena.BEACON_RADIUS)
		for beacon in arena.beacons:
			_check(
				"%s: beacon %s is free" % [map, beacon],
				arena.push_out(beacon, Match.PLAYER_RADIUS).is_equal_approx(beacon)
			)


func _round_needs_two_players() -> void:
	var game := Match.new("Harbor")
	game.add_fighter(1, "Ada")
	_run(game, 1.0)
	_check("one player waits", game.phase == Match.Phase.WAITING)
	game.add_fighter(2, "Bo")
	game.step(STEP)
	_check("two players play", game.phase == Match.Phase.PLAYING)
	game.remove_fighter(2)
	game.step(STEP)
	_check("and the last one waits again", game.phase == Match.Phase.WAITING)


func _lone_player_claims_and_scores() -> void:
	var game := _round()
	game.fighters[1].position = game.beacons[0].position
	_run(game, Match.CLAIM_SECONDS / 2)
	_check("a claim takes time", game.beacons[0].owner == 0 and game.beacons[0].claimer == 1)
	_run(game, Match.CLAIM_SECONDS / 2 + 0.1)
	_check("then the beacon is theirs", game.beacons[0].owner == 1)
	game.fighters[1].position = game.arena.spawns[0]
	_run(game, 5.0)
	_check("and scores from afar", absf(game.fighters[1].score - 5.1) < 0.3)
	_check("for nobody else", game.fighters[2].score == 0.0)


func _two_players_contest() -> void:
	var game := _round()
	game.fighters[1].position = game.beacons[0].position - Vector2(40, 0)
	game.fighters[2].position = game.beacons[0].position + Vector2(40, 0)
	_run(game, Match.CLAIM_SECONDS * 2)
	_check("a contested beacon stays free", game.beacons[0].owner == 0)


func _dash_knocks_back() -> void:
	var game := _round()
	game.fighters[1].position = Vector2(200, 450)
	game.fighters[2].position = Vector2(280, 450)
	game.set_input(1, Vector2.RIGHT, true)
	_run(game, 0.2)
	_check("the other is stunned", game.fighters[2].stun_left > 0.0)
	_run(game, 0.3)
	_check("and pushed away", game.fighters[2].position.x > 380.0)
	game.set_input(1, Vector2.RIGHT, true)
	game.step(STEP)
	_check("the next dash has to wait", game.fighters[1].dash_left == 0.0)


func _leaving_frees_beacons() -> void:
	var game := _round()
	game.beacons[0].owner = 2
	game.remove_fighter(2)
	_check("a player who leaves owns nothing", game.beacons[0].owner == 0)


func _round_ends_on_the_next_map() -> void:
	var game := _round()
	game.fighters[2].score = 30.0
	_run(game, Match.ROUND_SECONDS + 0.1)
	_check("the round ends", game.phase == Match.Phase.RESULTS)
	_check("with the best first", game.ranking()[0].id == 2)
	_run(game, Match.RESULTS_SECONDS + 0.1)
	_check("then the next map starts", game.arena.name == "Foundry")
	_check("at zero", game.fighters[2].score == 0.0)


func _snapshot_round_trip() -> void:
	var game := _round()
	game.beacons[1].owner = 2
	game.load_map("Foundry")
	_run(game, 1.0)
	var copy := Match.new("Harbor")
	copy.add_fighter(9, "gone")
	# As over the network.
	copy.apply(bytes_to_var(var_to_bytes(game.snapshot())), {1: "Ada", 2: "Bo"})
	_check("the copy is on the same map", copy.arena.name == "Foundry")
	_check("with the same players", copy.fighters.keys() == [1, 2])
	_check("and their names", copy.fighters[2].name == "Bo")
	_check("at the same place", copy.fighters[1].position == game.fighters[1].position)


func _bots_play_a_round() -> void:
	for map in Arena.names():
		var game := Match.new(map)
		var bots: Array[Bot] = []
		for id in range(1, 5):
			game.add_fighter(id, Bot.NAMES[id], true)
			bots.append(Bot.new(id))
		for tick in ceili(60.0 / STEP):
			for bot in bots:
				bot.think(game)
			game.step(STEP)
		var scorers := game.fighters.values().filter(
			func(fighter: Match.Fighter) -> bool: return fighter.score > 0.0
		)
		_check("%s: bots find their way to beacons" % map, scorers.size() >= 3)


## A running round of [param mode] with fighters 1 to [param count].
func _round_of(mode: Match.Mode, count: int) -> Match:
	var game := Match.new("Harbor", mode)
	for id in range(1, count + 1):
		game.add_fighter(id, "P%d" % id)
	game.step(STEP)
	return game


func _teams_are_even() -> void:
	var game := _round_of(Match.Mode.TEAM_RUSH, 4)
	var teams := game.fighters.values().map(func(fighter: Match.Fighter) -> int: return fighter.team)
	_check("newcomers even out the teams", teams == [0, 1, 0, 1])
	_check("a lobby's team is kept", game.add_fighter(5, "P5", false, 1).team == 1)


func _team_mates_claim_together() -> void:
	var game := _round_of(Match.Mode.TEAM_RUSH, 4)
	var beacon := game.beacons[0]
	game.fighters[1].position = beacon.position - Vector2(30, 0)
	game.fighters[3].position = beacon.position + Vector2(30, 0)
	_run(game, Match.CLAIM_SECONDS + 0.1)
	_check("two team mates claim a beacon", game.fighters.has(beacon.owner) and game.fighters[beacon.owner].team == 0)
	game.fighters[2].position = beacon.position
	game.fighters[1].position = game.arena.spawns[0]
	game.fighters[3].position = game.arena.spawns[2]
	_run(game, Match.CLAIM_SECONDS / 2)
	game.fighters[2].position = game.arena.spawns[1]
	game.fighters[4].position = beacon.position
	_run(game, Match.CLAIM_SECONDS / 2 + 0.1)
	_check("a team mate finishes a started claim", game.fighters[beacon.owner].team == 1)
	game.fighters[1].position = game.arena.spawns[0]
	game.fighters[1].velocity = Vector2.ZERO
	game.fighters[3].position = game.fighters[1].position + Vector2(60, 0)
	game.set_input(1, Vector2.RIGHT, true)
	_run(game, 0.2)
	_check("team mates do not knock each other", game.fighters[3].stun_left == 0.0)


func _team_rush_scores_for_the_team() -> void:
	var game := _round_of(Match.Mode.TEAM_RUSH, 4)
	game.beacons[0].owner = 3
	_run(game, 4.0)
	_check("a beacon scores for its team", absf(game.team_scores[0] - 4.0) < 0.2 and game.team_scores[1] == 0.0)
	_run(game, Match.ROUND_SECONDS)
	_check("the team ahead wins", game.has_won(1) and game.has_won(3) and not game.has_won(2))
	_check("and says so", game.winner_text() == "Team Blue wins")
	_check("the report agrees", {"stat": "wins", "value": 1} in RoundReport.of(game, 1).stats)


func _knockout_takes_lives() -> void:
	var game := _round_of(Match.Mode.KNOCKOUT, 3)
	var ada := game.fighters[1]
	var bo := game.fighters[2]
	for knock in Match.KNOCKOUT_LIVES:
		ada.position = Vector2(200, 450)
		bo.position = Vector2(270, 450)
		ada.velocity = Vector2.ZERO
		bo.velocity = Vector2.ZERO
		ada.dash_wait = 0.0
		bo.stun_left = 0.0
		game.set_input(1, Vector2.RIGHT, true)
		_run(game, 0.25)
		_check("one dash takes one life", bo.lives == Match.KNOCKOUT_LIVES - knock - 1)
	_check("then they are out", bo.out)
	var at := bo.position
	game.set_input(2, Vector2.LEFT, true)
	_run(game, 0.5)
	_check("and stand still", bo.position == at)
	_check("the round goes on with two", game.phase == Match.Phase.PLAYING)
	_check("who stands ranks first", game.ranking()[-1].id == 2)


func _last_one_standing_wins() -> void:
	var game := _round_of(Match.Mode.KNOCKOUT, 2)
	game.fighters[2].lives = 1
	game.fighters[1].position = Vector2(200, 450)
	game.fighters[2].position = Vector2(270, 450)
	game.set_input(1, Vector2.RIGHT, true)
	_run(game, 0.25)
	_check("the last one standing ends the round", game.phase == Match.Phase.RESULTS)
	_check("and wins it", game.has_won(1) and not game.has_won(2))
	_run(game, Match.RESULTS_SECONDS + 0.1)
	_check("everyone is back for the next", not game.fighters[2].out and game.fighters[2].lives == Match.KNOCKOUT_LIVES)


func _modes_survive_the_network() -> void:
	var game := _round_of(Match.Mode.TEAM_RUSH, 2)
	game.team_scores[1] = 12.0
	var copy := Match.new("Harbor")
	copy.apply(bytes_to_var(var_to_bytes(game.snapshot())), {})
	_check("the copy plays the same mode", copy.mode == Match.Mode.TEAM_RUSH)
	_check("with the teams", copy.fighters[2].team == 1 and copy.team_scores[1] == 12.0)
	game = _round_of(Match.Mode.KNOCKOUT, 2)
	game.fighters[2].lives = 0
	game.fighters[2].out = true
	copy.apply(bytes_to_var(var_to_bytes(game.snapshot())), {})
	_check("and who is out", copy.mode == Match.Mode.KNOCKOUT and copy.fighters[2].out)


func _lobby_values() -> void:
	var lobby := {"members": [
		{"user_id": "a", "values": {"team": "0", "ready": "yes"}},
		{"user_id": "b", "values": {"team": "1", "ready": "no"}},
		{"user_id": "c", "values": {}},
	]}
	_check("a newcomer joins the smaller team", LobbyTeams.values_for_newcomer(lobby) == {"team": "0", "ready": "no"})
	_check("teams by user", LobbyTeams.teams_of(lobby) == {"a": 0, "b": 1, "c": 0})
	_check("a mode is found by name", Match.mode_named("Team Rush") == Match.Mode.TEAM_RUSH)
	_check("and an unknown one is not", Match.mode_named("Tag") == -1)


func _server_options() -> void:
	var options := ServerOptions.new()
	var problem := options.read(["--server", "--name=EU #1", "--port=8000"])
	_check("good options are taken", problem.is_empty() and options.registration().name == "EU #1")
	_check("and the port", options.registration().game_port == 8000)
	_check("no address is sent unasked", not options.registration().has("address"))
	_check("a typo is refused", not ServerOptions.new().read(["--unverified", "--nmae=x"]).is_empty())
	_check("a bad port, too", not ServerOptions.new().read(["--unverified", "--port=99999"]).is_empty())
	options = ServerOptions.new()
	_check("a mode is taken", options.read(["--server", "--mode=Knockout"]).is_empty())
	_check("and listed", options.registration().mode == "Knockout")
	_check("an unknown one is not", not ServerOptions.new().read(["--mode=Tag"]).is_empty())


func _career_adds_up() -> void:
	var career := Career.new()
	career.add_round(true, 40)
	career.take('{"rounds": 4, "wins": 1, "best": 90}'.to_utf8_buffer())
	_check("a late save joins the first round", [career.rounds, career.wins, career.best] == [5, 2, 90])
	career.take("nonsense".to_utf8_buffer())
	career.take('{"rounds": "x", "wins": -3}'.to_utf8_buffer())
	_check("a broken save changes nothing", career.rounds == 5 and career.wins == 2)
	var copy := Career.new()
	copy.take(career.bytes())
	_check("what is written is read again", copy.best == 90 and copy.rounds == 5)


func _rounds_are_reported() -> void:
	var game := _round()
	var ada := game.fighters[1]
	for beacon in game.beacons:
		ada.position = beacon.position
		game.fighters[2].position = beacon.position + Vector2(0, Arena.BEACON_RADIUS * 2)
		_run(game, Match.CLAIM_SECONDS + 0.1)
	_check("every claim counts", ada.claims == game.beacons.size())
	_check("the first one is timed", ada.first_claim_ms > 1000 and ada.first_claim_ms < 5000)
	var report := RoundReport.of(game, 1)
	_check("a win is reported", {"stat": "wins", "value": 1} in report.stats)
	_check("and what is special", report.unlock == ["full-sweep", "untouchable"])
	ada.knocked = true
	_check("not after a knock", RoundReport.of(game, 1).unlock == ["full-sweep"])
	var other := RoundReport.of(game, 2)
	_check("the others get their round", other.stats == [{"stat": "rounds", "value": 1}])
	_check("without a made-up time", other.scores.size() == 1)
	_names_are_defined(report)
	game.load_map("Foundry")
	_check("the next round starts anew", ada.claims == 0 and not ada.swept and not ada.knocked)


## Every name the game reports is defined in progression.json.
func _names_are_defined(report: Dictionary) -> void:
	var definitions := FileAccess.get_file_as_string("res://progression.json")
	var defined: Dictionary = JSON.parse_string(definitions)
	var names := func(list: String) -> Array:
		return defined[list].map(func(item: Dictionary) -> String: return item.apiName)
	for stat: Dictionary in report.stats:
		_check("%s is a stat" % stat.stat, stat.stat in names.call("stats"))
	for score: Dictionary in report.scores:
		_check("%s is a leaderboard" % score.leaderboard, score.leaderboard in names.call("leaderboards"))
	for unlock: String in report.unlock + [RoundReport.PRACTICE]:
		_check("%s is an achievement" % unlock, unlock in names.call("achievements"))
