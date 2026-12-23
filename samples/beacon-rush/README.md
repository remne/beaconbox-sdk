# Beacon Rush

The sample game of the BeaconBox SDK for Godot: a top-down arena for 2 to 8 players.

Stand alone in a circle to claim its beacon. Every beacon you hold scores a point per second. A dash knocks others back. A round takes three minutes, then the next map starts.

It has three modes:

- **Rush:** every player for themselves. The most points win.
- **Team Rush:** two teams, Blue and Amber. Team mates claim beacons together, are not knocked by each other's dashes and score for their team.
- **Knockout:** every knock costs one of three lives. The last fighter standing wins; when the time runs out, more lives win.

## Try it

1. Copy the folder `godot/addons` of this repository into this folder, next to `project.godot`.
2. Open the project in Godot 4.7 or later and run it.

Choose the mode in the menu. **Practice against bots** works without BeaconBox. Servers and lobbies are listed when BeaconBox started the game.

## Host a game for friends

**Host a game for friends** makes your own game the server, and you play in it. Your friends see **Join** on you in BeaconBox. It needs the game's setting **Players can host in the game** under **Publishing Studio › Multiplayer**.

Friends reach you over the internet, so forward UDP ports `7777` and `7778` in your router to your computer. When a friend cannot reach you, the game says so. You are the admin: you can kick players and change the map.

A round played this way does not count for achievements and leaderboards: only a server with a key reports rounds.

## Play in a lobby

A lobby gathers players before a match, and is optional: everything above works without one. **Create a lobby** opens one that your friends join from your profile in BeaconBox; you can invite players there, or make it open to anyone, and then it is listed in everyone's menu.

In the lobby the owner chooses the mode and the map, everyone picks a team for Team Rush, and everyone says when they are ready. The owner then starts the match:

- **On your PC:** your game is the server, as with **Host a game for friends**, and BeaconBox sends everyone else to it. After one round everyone is back in the lobby.
- **On a server** from the list that plays the lobby's mode: everyone is sent there. The owner's **Leave** button takes everyone back to the lobby. A dedicated server does not know the lobby's teams; it puts players on even teams.

The lobby's settings (`mode`, `map`) and each member's values (`team`, `ready`) are the game's own text: BeaconBox keeps them and tells every member, but never reads them. See `scripts/lobby_screen.gd` and the lobby part of `scripts/main.gd`.

## Run a server

The same project is the dedicated server. Create a key under **Publishing Studio › Multiplayer** and set it as `BEACONBOX_SERVER_KEY`, then:

```
godot --headless --path samples/beacon-rush -- --server --name=EU-1
```

| Option | Default | |
|---|---|---|
| `--name` | `Beacon Rush` | Shown in the server list |
| `--region` | `local` | One of the regions in BeaconBox |
| `--address` | the sender's address | Where players connect, if it differs |
| `--port`, `--query-port` | `7777`, `7778` | Both UDP |
| `--map` | `Harbor` | `Harbor` or `Foundry` |
| `--mode` | `Rush` | `Rush`, `Team Rush` or `Knockout`; shown in the server list |
| `--max-players` | `8` | 2 to 8 |
| `--bots` | `0` | Make room when the server is full |
| `--unverified` | | No BeaconBox, and only this machine can connect |
| `--unlisted` | | No key and not in the server list; needs `--game-id` |
| `--game-id` | | The game's ID from Publishing Studio, for `--unlisted` |
| `--admins` | | BeaconBox user IDs, separated by commas: they can kick players and change the map |

Each option can also be an environment variable, such as `BEACONRUSH_NAME`; the admins are `BEACONBOX_SERVER_ADMINS`. Set a password with `BEACONRUSH_PASSWORD`, not on the command line, where other programs can see it.

### Without a key

Anyone can run a server without a key, if the game's setting **Friends can join players on unregistered servers** is on:

```
godot --headless --path samples/beacon-rush -- --server --unlisted --game-id=<your game's ID> --admins=<your user ID>
```

It is not in the server list. Players connect to its address, and their friends then see **Join** on them. It checks tickets with BeaconBox's public keys, and reports no rounds. Copy your user ID from your profile in BeaconBox.

### Achievements and leaderboards

The server reports each round: wins, claimed beacons, the score. The definitions are in `progression.json`. Import that file under **Publishing Studio › Progression** of your own game.

### In Docker

Export the preset **Linux Server**, then build the image and start it:

```
cd samples/beacon-rush
mkdir -p build/server
godot --headless --export-release "Linux Server" build/server/beacon-rush.x86_64
docker build -t beacon-rush-server -f deploy/Dockerfile build
BEACONBOX_SERVER_KEY=... docker compose -f deploy/docker-compose.yml up -d
```

## Read the code

| File | |
|---|---|
| `scripts/main.gd` | Starts as server or with the menu; joins from BeaconBox; starts a lobby's match |
| `scripts/game.gd` | Networking: input to the server, snapshots back |
| `scripts/match.gd` | The rules of the three modes, without graphics or networking |
| `scripts/arena.gd`, `scripts/bot.gd` | Maps and bots |
| `scripts/career.gd`, `scripts/career_save.gd` | The player's record, kept as a cloud save |
| `scripts/round_report.gd` | What a round means for achievements, stats and leaderboards |
| `scripts/menu.gd`, `scripts/view.gd` | The server list, the Host button and the drawing |
| `scripts/admin_panel.gd` | Kick and change the map, for admins |
| `scripts/lobby_screen.gd`, `scripts/lobby_teams.gd` | The lobby: members, teams, ready, the owner's settings and start |
