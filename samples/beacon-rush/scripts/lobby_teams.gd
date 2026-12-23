class_name LobbyTeams
extends RefCounted
## The teams in a lobby, from each member's [code]team[/code] value: "0" or
## "1". Without BeaconBox, so the rules tests check it.


## The team in [param values]: 0 or 1.
static func team_of(values: Dictionary) -> int:
	return 1 if values.get("team") == "1" else 0


## Puts a player who just came on the smaller team, not ready.
static func values_for_newcomer(lobby: Dictionary) -> Dictionary:
	var blue := 0
	var placed := 0
	# The newcomer is among the members already, without a team.
	for member: Dictionary in lobby.members:
		if member.values.has("team"):
			placed += 1
			blue += 1 if team_of(member.values) == 0 else 0
	return {"team": "0" if blue * 2 <= placed else "1", "ready": "no"}


## The lobby's teams by user ID, as [method Game.start_host] takes them.
static func teams_of(lobby: Dictionary) -> Dictionary:
	var teams := {}
	for member: Dictionary in lobby.members:
		teams[member.user_id] = team_of(member.values)
	return teams
