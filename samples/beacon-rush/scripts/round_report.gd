class_name RoundReport
extends RefCounted
## What a round means for a player's achievements, stats and leaderboards.
## The server reports it, so nobody can make up a win on their own PC. The
## names are those of the game's definitions in the Publishing Studio.

## Unlocked by the player's own game, after a round of practice.
const PRACTICE := "warm-up"


## The report for fighter [param id] when a round ended, as
## [method BeaconBox.report_player_progress] takes it.
static func of(rules: Match, id: int) -> Dictionary:
	var fighter := rules.fighters[id]
	var won := rules.ranking()[0].id == id
	var report := {
		"stats": [{"stat": "rounds", "value": 1}],
		"scores": [{"leaderboard": "best-round", "score": int(fighter.score)}],
		"unlock": [],
	}
	if won:
		report.stats.append({"stat": "wins", "value": 1})
	if fighter.claims > 0:
		report.stats.append({"stat": "beacons", "value": fighter.claims})
		report.scores.append({"leaderboard": "first-claim", "score": fighter.first_claim_ms})
	if fighter.swept:
		report.unlock.append("full-sweep")
	if won and not fighter.knocked:
		report.unlock.append("untouchable")
	return report
