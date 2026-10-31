# Gomoku

A Gomoku game with an AI opponent, built for the 42 Gomoku project.
The AI is written in C++ (Minimax family) and the game is played in a web interface.

## Features

- Play against the AI (easy, medium, hard) and choose your color.
- Play against another human on the same computer (hotseat), with a move-suggestion button.
- AI vs AI mode.
- A timer showing how long the AI took to find its move.
- User accounts, game history and a leaderboard.

## Rules implemented

- 19x19 board, no limit on the number of stones.
- Five or more stones in a row wins.
- **Captures** (Pente / Ninuki-renju style): flanking exactly two opponent stones removes them. Capturing 10 stones wins the game.
- **Endgame capture**: a five wins only if the opponent cannot break it by capturing a pair. If a player already lost four pairs and the opponent can capture one more, the opponent wins.
- **No double-three**: a move that creates two free-threes is forbidden, unless the move captures a pair.
- A stone can be placed inside a flanked position without being captured.

## Requirements

- A C++17 compiler (`c++`)
- Node.js (compatible with Vite) and npm
- Internet access on the first run, to install the npm dependencies

## Build and run

```sh
make
```

This builds the `Gomoku` engine, installs the backend and frontend dependencies if they are missing, and starts three services:

| Service | Address |
|---|---|
| REST API (accounts, leaderboard) | http://localhost:3001 |
| WebSocket game server | ws://localhost:8080 |
| Web interface | http://localhost:5173 |

Open http://localhost:5173 and press `Ctrl+C` in the terminal to stop everything.

Before the first run, copy the frontend environment file and check the API address:

```sh
cp frontend/.env_example frontend/.env
# frontend/.env must contain:
# VITE_API_URL=http://localhost:3001
```

### Makefile rules

| Rule | Description |
|---|---|
| `make` / `make run` | Build the engine, install dependencies, start all services |
| `make all` | Build only the `Gomoku` executable |
| `make install` | Install the npm dependencies if missing |
| `make clean` | Remove the object files |
| `make fclean` | Remove the object files and the `Gomoku` executable |
| `make re` | `fclean` then `all` |

Note: `./Gomoku` is the game engine. It reads commands on its standard input and is started automatically by the WebSocket server, so running it by hand shows nothing.

## Project structure

```
engine/
  include/Rules.hpp, AI.hpp    Headers
  src/Rules.cpp                Game rules (captures, double-three, win checks, hashing)
  src/AI.cpp                   Search algorithm and heuristic
  server_main.cpp              Text protocol used by the backend (stdin / stdout)
backend/
  server.js                    WebSocket server, starts and talks to the engine
  api.js, routes/, db.js       REST API, SQLite database, accounts, leaderboard
frontend/                      React + Vite + Tailwind web interface
```

## Engine protocol

The engine reads one command per line and answers with one JSON line.

| Command | Description |
|---|---|
| `NEW_GAME <pvai\|pvp\|aivai> <black\|white> [easy\|medium\|hard]` | Start a new game |
| `MOVE x y` | Play a human move |
| `AI_MOVE` | Ask the AI to play (the answer includes `timeMs`) |
| `HINT` | Suggest a move for the player to move, without playing it |

## How the AI works

### Search

- **Negamax-style Minimax with alpha-beta pruning**, using principal variation search (null window, then re-search when needed).
- **Iterative deepening**: depth 1, 2, 3... until the time limit is reached. The last fully completed depth gives the move.
- **Time limit**: 0.45 s per move on hard (0.20 s medium, 0.05 s easy). The time is checked every 64 nodes.
- **Depth**: up to 20 levels allowed; about 10 levels are reached on average on hard.
- **Transposition table** (1M entries) with Zobrist hashing, which includes the captured-stone counts and the side to move.
- **Move ordering**: transposition-table move, then two killer moves per ply, then a static ranking.
- **Forced moves**: if the opponent threatens a five, only the winning move, the block, or a capture is searched.
- **Immediate wins** are played without searching.

### Search space

Candidate moves are the empty cells within one cell of an existing stone (two at the root). Only the best 4 to 10 candidates per node are searched, depending on the remaining depth. Moves that would create a double-three are filtered out.

### Heuristic

The board value is the AI's score minus the opponent's score. It takes into account:

- **Alignments**: lines of 2, 3, 4 and 5 stones, each line counted once.
- **Space**: a line that cannot reach five stones (blocked by the border or opponent stones) is ignored.
- **Freedom**: open, half-open and blocked lines get different weights.
- **Split lines**: patterns such as `XX_X`, `X_XX`, `XX_XX`.
- **Potential captures**: a stone that can be captured next turn is penalized.
- **Captures**: the number of captured stones, squared, for both players.
- **Figures**: combinations such as double open three, four plus open three, double four.
- **Side to move**: for example an open four for the player who does not move cannot be stopped.
- **Both players**: every term is computed for each color.
- **Dynamic part**: the opponent's recent moves are remembered, and lines he seems to be building are weighted.

## Debugging

The engine prints the reached depth and the number of nodes searched for each AI move on `stderr`.

## Tests

Backend tests are in `backend/test/` and run with `npm test` inside the `backend` folder.
