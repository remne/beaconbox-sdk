# Beacon Rush

The sample game of the BeaconBox SDK for Godot: a top-down arena for 2 to 8 players.

Stand alone in a circle to claim its beacon. Every beacon you hold scores a point per second. A dash knocks others back. A round takes three minutes, then the next map starts.

## Try it

1. Copy the folder `godot/addons` of this repository into this folder, next to `project.godot`.
2. Open the project in Godot 4.7 or later and run it.

**Practice against bots** works without BeaconBox. Servers are listed when BeaconBox started the game.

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
| `--max-players` | `8` | 2 to 8 |
| `--bots` | `0` | Make room when the server is full |
| `--unverified` | | No BeaconBox, and only this machine can connect |

Each option can also be an environment variable, such as `BEACONRUSH_NAME`. Set a password with `BEACONRUSH_PASSWORD`, not on the command line, where other programs can see it.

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
| `scripts/main.gd` | Starts as server or with the menu; joins from BeaconBox |
| `scripts/game.gd` | Networking: input to the server, snapshots back |
| `scripts/match.gd` | The rules, without graphics or networking |
| `scripts/arena.gd`, `scripts/bot.gd` | Maps and bots |
| `scripts/career.gd`, `scripts/career_save.gd` | The player's record, kept as a cloud save |
| `scripts/round_report.gd` | What a round means for achievements, stats and leaderboards |
| `scripts/menu.gd`, `scripts/view.gd` | The server list and the drawing |
