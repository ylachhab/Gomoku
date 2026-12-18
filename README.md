# Gomoku AI

A browser-based Gomoku game with a C++ search engine. Play against the AI,
take turns with a friend on one device, or watch two AI players compete.
This is a playable 42 Network project.

![Local Gomoku match with black and white stones, move history and AI controls](docs/ai-match.webp)

## Run locally

Use a C++17 compiler, Make, and Node.js with npm. Node 24 was used for the
local check. The backend uses the native `better-sqlite3` module.

```sh
git clone https://github.com/ylachhab/Gomoku.git
cd Gomoku
cp -n frontend/.env_example frontend/.env
make run
```

Set `VITE_API_URL=http://localhost:3001` in your local frontend environment
if necessary. Open <http://localhost:5173>. The REST API uses port 3001 and
the game WebSocket uses port 8080. Press Ctrl+C when finished. The default
`make` target and `make all` build only the engine.

If the API or game service reports `SQLITE_BUSY` on the first start, stop
the launcher and start the components in order. Run `make all` and
`make install`, then open three terminals at the repository root.

1. Run `node backend/api.js`. Wait for the API to announce port 3001.
2. Run `node backend/server.js` for the game service.
3. Run `npm --prefix frontend run dev -- --port 5173 --strictPort`.

## Play

Start a game and choose a mode, color and difficulty where applicable.
Place five stones in a row or capture ten opposing stones to win. The
rules also cover double-three restrictions and cases where an apparent
five can be broken by a capture. The interface shows captures, move history
and AI thinking time. Accounts, match history and leaderboards use the REST API.

## Architecture

```mermaid
flowchart LR
    UI["React and Vite board"] -->|"REST"| API["Express API"]
    API --> DB[("SQLite")]
    UI -->|"WebSocket"| WS["Node.js game service"]
    WS -->|"stdin / JSON stdout"| ENGINE["C++17 engine"]
    ENGINE --> RULES["Move validation and search"]
```

- `engine/` owns board rules and search. The engine speaks a line-oriented
  protocol so it can also run directly from a terminal.
- `backend/` connects players and engine processes, with a separate API
  for accounts, records and leaderboard data.
- `frontend/` handles the board, game controls and match presentation
  using React, Vite and Tailwind CSS.

## Engineering details

- **Search budget.** Iterative deepening keeps a move from the last completed
  search depth. Alpha-beta pruning, principal variation search and move
  ordering reduce work on lower-value branches. Difficulty selects a search budget.
- **Board state.** Zobrist hashing includes the side to move and captures
  for the transposition table. Move and undo operations let the search
  explore candidate positions while preserving the current match.
- **Rules and transport.** The engine owns capture and win decisions.
  The WebSocket service translates browser messages into engine commands
  and forwards structured results.

## Engine smoke check

```sh
make all
printf 'NEW_GAME pvai black easy\nMOVE 9 9\nAI_MOVE\n' | ./Gomoku
```

Expect three JSON replies for game creation, a player move and an AI move.
In a game, `HINT` asks for a suggestion without placing a stone. Engine
diagnostics go to standard error.

The committed backend package lists test scripts whose `backend/test/`
files are absent from the current default branch. Use the engine smoke
check and the browser flow above as the available verification paths.
