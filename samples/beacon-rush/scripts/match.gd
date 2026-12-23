class_name Match
extends RefCounted
## The rules, without graphics or networking: the server and the practice
## mode step it, and players draw its snapshots.
##
## Stand alone in a beacon's circle to claim it. Each beacon gives its owner
## a point per second. A dash knocks others back.
##
## Three modes: in Rush everyone plays for themselves. In Team Rush two
## teams claim beacons together and score for their team. In Knockout every
## knock costs a life, and the last fighter standing wins.

enum Phase { WAITING, PLAYING, RESULTS }
enum Mode { RUSH, TEAM_RUSH, KNOCKOUT }

## As players and the server list see the modes.
const MODE_NAMES: Array[String] = ["Rush", "Team Rush", "Knockout"]
const TEAM_NAMES: Array[String] = ["Blue", "Amber"]
const KNOCKOUT_LIVES := 3

const PLAYER_RADIUS := 22.0
const ROUND_SECONDS := 180.0
const RESULTS_SECONDS := 10.0
const CLAIM_SECONDS := 1.5
const MIN_PLAYERS := 2
const MAX_PLAYERS := 8

const _SPEED := 330.0
const _ACCELERATION := 2600.0
const _DASH_SPEED := 950.0
const _DASH_SECONDS := 0.16
const _DASH_COOLDOWN := 1.4
const _KNOCK_SPEED := 800.0
const _STUN_SECONDS := 0.4
## No fighter or team has it: bots count down from -1, players up from 1.
const _NO_SIDE := -1000

## What a player does and where they are.
class Fighter:
	var id: int
	var name: String
	## Their color: the lowest free number from 0.
	var slot: int
	var is_bot := false
	var position := Vector2.ZERO
	var velocity := Vector2.ZERO
	var score := 0.0
	var move := Vector2.ZERO
	var wants_dash := false
	var dash_left := 0.0
	var dash_wait := 0.0
	var stun_left := 0.0
	## 0 or 1; it counts in Team Rush.
	var team := 0
	## Knockout: knocks left before they are out.
	var lives := KNOCKOUT_LIVES
	## Knockout: out of this round; they watch.
	var out := false
	## What happened in this round.
	var claims := 0
	var first_claim_ms := 0
	var swept := false
	var knocked := false


class Beacon:
	var position: Vector2
	## The owner's ID, 0 for nobody.
	var owner := 0
	var claimer := 0
	## 0 to 1.
	var progress := 0.0


var arena: Arena
var mode := Mode.RUSH
var phase := Phase.WAITING
var time_left := 0.0
var fighters: Dictionary[int, Fighter] = {}
var beacons: Array[Beacon] = []
## Team Rush: the points of each team.
var team_scores: Array[float] = [0.0, 0.0]


func _init(map_name: String, game_mode := Mode.RUSH) -> void:
	mode = game_mode
	load_map(map_name)


## The mode called [param text], as in [constant MODE_NAMES]; -1 for none.
static func mode_named(text: String) -> int:
	return MODE_NAMES.find(text)


## Whether [param a] and [param b] play on the same side: in Team Rush a
## team, otherwise each fighter alone.
func same_side(a: Fighter, b: Fighter) -> bool:
	return a.id == b.id or (mode == Mode.TEAM_RUSH and a.team == b.team)


## Whether [param id] won the round that ended.
func has_won(id: int) -> bool:
	if not fighters.has(id):
		return false
	if mode == Mode.TEAM_RUSH:
		return winning_team() == fighters[id].team
	return ranking()[0].id == id


## Team Rush: the team ahead, or -1 for a draw.
func winning_team() -> int:
	if int(team_scores[0]) == int(team_scores[1]):
		return -1
	return 0 if team_scores[0] > team_scores[1] else 1


## What the results say.
func winner_text() -> String:
	if mode == Mode.TEAM_RUSH:
		var team := winning_team()
		return "A draw" if team == -1 else "Team %s wins" % TEAM_NAMES[team]
	var order := ranking()
	return "" if order.is_empty() else "%s wins" % order[0].name


## Puts everyone on [param map_name] and waits for a round.
func load_map(map_name: String) -> void:
	arena = Arena.new(map_name)
	phase = Phase.WAITING
	time_left = 0.0
	_reset_round()


## Adds a fighter on [param team], or on the smaller team for -1.
func add_fighter(id: int, fighter_name: String, is_bot := false, team := -1) -> Fighter:
	var fighter := Fighter.new()
	fighter.id = id
	fighter.name = fighter_name
	fighter.is_bot = is_bot
	fighter.team = team if team == 0 or team == 1 else _smaller_team()
	# Who comes during a round of Knockout waits for the next.
	fighter.out = mode == Mode.KNOCKOUT and phase == Phase.PLAYING
	var taken := fighters.values().map(func(other: Fighter) -> int: return other.slot)
	while fighter.slot in taken:
		fighter.slot += 1
	fighters[id] = fighter
	_spawn(fighter)
	return fighter


func remove_fighter(id: int) -> void:
	fighters.erase(id)
	_free_beacons_of(id)


func _free_beacons_of(id: int) -> void:
	for beacon in beacons:
		if beacon.owner == id:
			beacon.owner = 0
		if beacon.claimer == id:
			beacon.claimer = 0
			beacon.progress = 0.0


## What player [param id] presses. A wish to dash stays until the next step.
func set_input(id: int, move: Vector2, dash: bool) -> void:
	var fighter: Fighter = fighters.get(id)
	if fighter == null or not move.is_finite():
		return
	fighter.move = move.limit_length(1.0)
	fighter.wants_dash = fighter.wants_dash or dash


func step(delta: float) -> void:
	_step_phase(delta)
	for fighter: Fighter in fighters.values():
		_step_fighter(fighter, delta)
	_collide()
	if phase == Phase.PLAYING:
		for beacon in beacons:
			_step_beacon(beacon, delta)


## The fighters, best first. In Knockout who stands beats who is out, and
## more lives beat more points.
func ranking() -> Array[Fighter]:
	var order: Array[Fighter] = []
	order.assign(fighters.values())
	order.sort_custom(
		func(a: Fighter, b: Fighter) -> bool:
			if mode == Mode.KNOCKOUT and (a.out != b.out or a.lives != b.lives):
				return b.out if a.out != b.out else a.lives > b.lives
			return a.slot < b.slot if int(a.score) == int(b.score) else a.score > b.score
	)
	return order


## What players need to draw this moment.
func snapshot() -> Array:
	var people := []
	for fighter: Fighter in fighters.values():
		people.append([
			fighter.id, fighter.slot, fighter.position, fighter.velocity, int(fighter.score),
			fighter.dash_left > 0.0, fighter.stun_left > 0.0, fighter.dash_wait,
			fighter.team, fighter.lives, fighter.out,
		])
	var places := beacons.map(
		func(beacon: Beacon) -> Array: return [beacon.owner, beacon.claimer, beacon.progress]
	)
	return [arena.name, phase, time_left, people, places, mode, team_scores]


## Takes over a server's [method snapshot]. The server is trusted: it was
## chosen by the player, and its data only moves pictures.
func apply(data: Array, names: Dictionary) -> void:
	mode = data[5]
	if data[0] != arena.name:
		load_map(data[0])
	phase = data[1]
	time_left = data[2]
	var here := {}
	for person: Array in data[3]:
		var id: int = person[0]
		here[id] = true
		if not fighters.has(id):
			add_fighter(id, "")
			fighters[id].position = person[2]
		var fighter := fighters[id]
		fighter.name = names.get(id, "…")
		fighter.slot = person[1]
		# Near enough is smoothed; a respawn is a jump.
		var target: Vector2 = person[2]
		var gap := fighter.position.distance_to(target)
		fighter.position = target if gap > 200.0 else fighter.position.lerp(target, 0.4)
		fighter.velocity = person[3]
		fighter.score = person[4]
		fighter.dash_left = _DASH_SECONDS if person[5] else 0.0
		fighter.stun_left = _STUN_SECONDS if person[6] else 0.0
		fighter.dash_wait = person[7]
		fighter.team = person[8]
		fighter.lives = person[9]
		fighter.out = person[10]
	for id: int in fighters.keys():
		if not here.has(id):
			remove_fighter(id)
	for index in mini(beacons.size(), data[4].size()):
		beacons[index].owner = data[4][index][0]
		beacons[index].claimer = data[4][index][1]
		beacons[index].progress = data[4][index][2]
	team_scores.assign(data[6])


## Moves the pictures on between two snapshots.
func glide(delta: float) -> void:
	for fighter: Fighter in fighters.values():
		if fighter.out:
			continue
		fighter.position = arena.push_out(
			fighter.position + fighter.velocity * delta, PLAYER_RADIUS
		)
	time_left = maxf(time_left - delta, 0.0)


func _step_phase(delta: float) -> void:
	time_left = maxf(time_left - delta, 0.0)
	match phase:
		Phase.WAITING:
			if fighters.size() >= MIN_PLAYERS:
				_reset_round()
				phase = Phase.PLAYING
				time_left = ROUND_SECONDS
		Phase.PLAYING:
			if fighters.size() < MIN_PLAYERS:
				phase = Phase.WAITING
				time_left = 0.0
			elif time_left == 0.0 or (mode == Mode.KNOCKOUT and _standing() <= 1):
				phase = Phase.RESULTS
				time_left = RESULTS_SECONDS
		Phase.RESULTS:
			if time_left == 0.0:
				load_map(Arena.after(arena.name))


func _reset_round() -> void:
	team_scores.assign([0.0, 0.0])
	beacons.clear()
	for place in arena.beacons:
		var beacon := Beacon.new()
		beacon.position = place
		beacons.append(beacon)
	for fighter: Fighter in fighters.values():
		fighter.score = 0.0
		fighter.claims = 0
		fighter.first_claim_ms = 0
		fighter.swept = false
		fighter.knocked = false
		fighter.lives = KNOCKOUT_LIVES
		fighter.out = false
		_spawn(fighter)


func _spawn(fighter: Fighter) -> void:
	fighter.position = arena.spawns[fighter.slot % arena.spawns.size()]
	fighter.velocity = Vector2.ZERO
	fighter.dash_left = 0.0
	fighter.dash_wait = 0.0
	fighter.stun_left = 0.0


func _smaller_team() -> int:
	var blue := fighters.values().filter(func(other: Fighter) -> bool: return other.team == 0)
	return 0 if blue.size() * 2 <= fighters.size() else 1


func _standing() -> int:
	return fighters.values().filter(func(fighter: Fighter) -> bool: return not fighter.out).size()


func _step_fighter(fighter: Fighter, delta: float) -> void:
	if fighter.out:
		fighter.velocity = Vector2.ZERO
		fighter.wants_dash = false
		return
	fighter.dash_wait = maxf(fighter.dash_wait - delta, 0.0)
	fighter.dash_left = maxf(fighter.dash_left - delta, 0.0)
	fighter.stun_left = maxf(fighter.stun_left - delta, 0.0)
	if fighter.stun_left > 0.0:
		fighter.velocity = fighter.velocity.move_toward(Vector2.ZERO, _ACCELERATION * 0.5 * delta)
	elif fighter.dash_left == 0.0:
		if fighter.wants_dash and fighter.dash_wait == 0.0 and fighter.move != Vector2.ZERO:
			fighter.velocity = fighter.move.normalized() * _DASH_SPEED
			fighter.dash_left = _DASH_SECONDS
			fighter.dash_wait = _DASH_COOLDOWN
		else:
			fighter.velocity = fighter.velocity.move_toward(
				fighter.move * _SPEED, _ACCELERATION * delta
			)
	fighter.wants_dash = false
	fighter.position = arena.push_out(fighter.position + fighter.velocity * delta, PLAYER_RADIUS)


func _collide() -> void:
	var everyone := fighters.values()
	for first in everyone.size():
		for second in range(first + 1, everyone.size()):
			var a: Fighter = everyone[first]
			var b: Fighter = everyone[second]
			if a.out or b.out:
				continue
			var apart := b.position - a.position
			var overlap := PLAYER_RADIUS * 2 - apart.length()
			if overlap <= 0.0:
				continue
			var way := apart.normalized() if apart != Vector2.ZERO else Vector2.RIGHT
			a.position = arena.push_out(a.position - way * overlap / 2, PLAYER_RADIUS)
			b.position = arena.push_out(b.position + way * overlap / 2, PLAYER_RADIUS)
			var a_dashes := a.dash_left > 0.0
			var b_dashes := b.dash_left > 0.0
			# Team mates pass each other.
			if a_dashes and not same_side(a, b):
				_knock(b, way)
			if b_dashes and not same_side(a, b):
				_knock(a, -way)


func _knock(fighter: Fighter, way: Vector2) -> void:
	# One dash takes one life, however long the touch lasts.
	if mode == Mode.KNOCKOUT and phase == Phase.PLAYING and fighter.stun_left == 0.0:
		fighter.lives -= 1
		if fighter.lives == 0:
			fighter.out = true
			_free_beacons_of(fighter.id)
	fighter.velocity = way * _KNOCK_SPEED
	fighter.stun_left = _STUN_SECONDS
	fighter.dash_left = 0.0
	fighter.knocked = fighter.knocked or phase == Phase.PLAYING


func _step_beacon(beacon: Beacon, delta: float) -> void:
	# Who stands in the circle, by side: a fighter, or in Team Rush a team.
	var sides := {}
	for fighter: Fighter in fighters.values():
		if not fighter.out and fighter.position.distance_to(beacon.position) <= Arena.BEACON_RADIUS:
			var side := _side(fighter)
			if not sides.has(side) or fighter.id == beacon.claimer:
				sides[side] = fighter
	var owner: Fighter = fighters.get(beacon.owner)
	var side_of_owner := _side(owner) if owner != null else _NO_SIDE
	if sides.size() == 1 and sides.keys()[0] != side_of_owner:
		var claimer: Fighter = sides.values()[0]
		var before: Fighter = fighters.get(beacon.claimer)
		# A team mate goes on with the claim; anyone else starts anew.
		if before == null or not same_side(before, claimer):
			beacon.progress = 0.0
		beacon.claimer = claimer.id
		beacon.progress += delta / CLAIM_SECONDS
		if beacon.progress >= 1.0:
			beacon.owner = beacon.claimer
			beacon.claimer = 0
			beacon.progress = 0.0
			_count_claim(claimer)
			owner = claimer
	elif sides.size() <= 1:
		# Nobody, or the owner's side, is there: a started claim fades. With
		# two or more sides it is contested and stands still.
		beacon.progress = maxf(beacon.progress - delta / CLAIM_SECONDS, 0.0)
		if beacon.progress == 0.0:
			beacon.claimer = 0
	if owner != null:
		owner.score += delta
		if mode == Mode.TEAM_RUSH:
			team_scores[owner.team] += delta


func _side(fighter: Fighter) -> int:
	return fighter.team if mode == Mode.TEAM_RUSH else fighter.id


func _count_claim(fighter: Fighter) -> void:
	if fighter.claims == 0:
		fighter.first_claim_ms = roundi((ROUND_SECONDS - time_left) * 1000.0)
	fighter.claims += 1
	fighter.swept = fighter.swept or beacons.all(
		func(beacon: Beacon) -> bool:
			return fighters.has(beacon.owner) and same_side(fighters[beacon.owner], fighter)
	)
