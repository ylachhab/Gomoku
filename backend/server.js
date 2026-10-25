const { spawn } = require("child_process");
const readline = require("readline");
const WebSocket = require("ws");
const path = require("path");

const db = require("./db");
const { tokenMatches } = require("./auth");
const { recordGame } = require("./games");

const PORT = process.env.WS_PORT || 8080;
// GOMOKU_BIN lets the tests plug in a fake engine.
const ENGINE_PATH =
  process.env.GOMOKU_BIN || path.join(__dirname, "..", "Gomoku");

const wss = new WebSocket.Server({ port: PORT });
console.log(`WebSocket server listening on ws://localhost:${PORT}`);

const getUser = db.prepare(
  "SELECT id, username, token_hash FROM users WHERE id = ?",
);

// Returns { id, username } if userId + token are valid, otherwise null.
// The same answer for "no such user" and "wrong token".
function authenticate(userId, token) {
  if (!Number.isSafeInteger(userId) || userId <= 0 || typeof token !== "string")
    return null;
  const row = getUser.get(userId);
  if (!row || !tokenMatches(token, row.token_hash)) return null;
  return { id: row.id, username: row.username };
}

function sendError(ws, message, code) {
  if (ws.readyState !== WebSocket.OPEN) return;
  const err = { type: "error", message };
  if (code) err.code = code;
  ws.send(JSON.stringify(err));
}

// A move the engine accepted (the other results are rejections).
const ACCEPTED = new Set(["OK", "WIN_ALIGNMENT", "WIN_CAPTURE"]);

let connectionCount = 0;

// Every browser connection gets its OWN engine process, its own game state and
// its own busy flag, so two players can never interfere with each other.
wss.on("connection", (ws) => {
  const id = ++connectionCount;
  const log = (...args) => console.log(`[#${id}]`, ...args);
  log("client connected");

  // `recorded: true` at the start = nothing to record until a game begins.
  let game = {
    mode: null,
    humanColor: null,
    user: null,
    humanMoves: 0,
    recorded: true,
  };
  let engineAlive = true;

  // true from the moment a command is sent to the engine until its final reply
  // (for a human move in pvai, "final" = the AI's answer). While busy, new
  // commands are refused so nothing queues up behind the AI's thinking time.
  let busy = false;

  const engine = spawn(ENGINE_PATH);
  const engineOut = readline.createInterface({ input: engine.stdout });

  function engineStopped() {
    if (!engineAlive) return;
    engineAlive = false;
    busy = false;
    sendError(ws, "The game engine stopped", "ENGINE_DOWN");
  }

  engine.stderr.on("data", (data) => {
    console.error(`[#${id}] engine stderr:`, data.toString().trim());
  });
  engine.stdin.on("error", () => {
    // writing to a dead engine (EPIPE) must not crash the server
  });
  engine.on("error", (error) => {
    console.error(`[#${id}] failed to start the engine:`, error.message);
    engineStopped();
  });
  engine.on("exit", (code, signal) => {
    log("engine exited:", { code, signal });
    engineStopped();
  });

  // Returns true (and tells the client why) if a new command cannot be sent now.
  function refuse() {
    if (!engineAlive) {
      sendError(ws, "The game engine stopped", "ENGINE_DOWN");
      return true;
    }
    if (busy) {
      sendError(ws, "Please wait for the current action to finish", "BUSY");
      return true;
    }
    return false;
  }

  function toEngine(command) {
    busy = true;
    engine.stdin.write(command + "\n");
  }

  // Counts the human's moves, notes suggestions, and saves the result when the
  // game ends. Everything comes from the engine's replies: the browser can
  // never tell us who won.
  function trackGame(msg) {
    if (msg.type === "suggest") {
      busy = false;
      ws.send(JSON.stringify(msg));
    }
    if (msg.type !== "move" || !ACCEPTED.has(msg.result)) return;

    if (msg.player === game.humanColor) game.humanMoves++;

    if (!msg.winner || game.recorded || !game.user || game.mode !== "pvai")
      return;
    game.recorded = true; // never record the same game twice

    // The engine counts captured STONES (+2 per capture); we store pairs.
    const black = Math.floor(msg.capturesBlack / 2);
    const white = Math.floor(msg.capturesWhite / 2);
    const humanIsBlack = game.humanColor === "BLACK";
    const result = msg.winner === game.humanColor ? "win" : "loss";

    try {
      const score = recordGame({
        userId: game.user.id,
        mode: "pvai",
        humanColor: game.humanColor,
        result,
        humanMoves: game.humanMoves,
        humanCapture: humanIsBlack ? black : white,
        aiCapture: humanIsBlack ? white : black,
      });
      log(`recorded: ${game.user.username} ${result}, score ${score}`);
      if (ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({ type: "game_recorded", result, score }));
      }
    } catch (error) {
      console.error(`[#${id}] could not record the game:`, error.message);
    }
  }

  ws.on("message", (message) => {
    let data;
    try {
      data = JSON.parse(message.toString());
    } catch (e) {
      sendError(ws, "Invalid JSON");
      return;
    }

    if (!data || typeof data.type !== "string") {
      sendError(ws, "Invalid message format");
      return;
    }

    if (data.type === "move") {
      const { x, y } = data;
      log("move:", x, y);
      if (
        !Number.isInteger(x) ||
        !Number.isInteger(y) ||
        x < 0 ||
        x > 18 ||
        y < 0 ||
        y > 18
      ) {
        sendError(ws, "x and y must be integers between 0 and 18");
        return;
      }
      if (refuse()) return;
      toEngine(`MOVE ${x} ${y}`);
    } else if (data.type === "new_game") {
      const mode = data.mode;
      const humanColor = data.humanColor || "black";
      if (mode !== "pvai" && mode !== "pvp") {
        sendError(ws, "Mode must be pvai or pvp");
        return;
      }
      if (humanColor !== "black" && humanColor !== "white") {
        sendError(ws, "humanColor must be black or white");
        return;
      }

      // No credentials = guest (unranked). Credentials that do not check out
      // are an error: never silently play unranked.
      let user = null;
      if (data.userId !== undefined || data.token !== undefined) {
        user = authenticate(data.userId, data.token);
        if (!user) {
          sendError(ws, "Invalid user ID or token", "AUTH_FAILED");
          return;
        }
      }

      if (refuse()) return; // must come BEFORE changing `game`

      game = {
        mode,
        humanColor: humanColor.toUpperCase(),
        user,
        humanMoves: 0,
        recorded: false,
      };
      toEngine(`NEW_GAME ${mode} ${humanColor}`);
    } else if (data.type === "hint") {
      if (refuse()) return;

      if (game.mode !== "pvp") {
        ws.send(
          JSON.stringify({
            type: "error",
            code: "INVALID",
            message: "Hints are only available in PvP mode",
          }),
        );
        return;
      }

      busy = true;
      toEngine("HINT");
    } else {
      sendError(ws, "Unknown message type");
    }
  });

  // Relay every line this connection's engine prints back to this browser
  engineOut.on("line", (line) => {
    log("engine said:", line);
    if (ws.readyState === WebSocket.OPEN) ws.send(line);

    try {
      const msg = JSON.parse(line);
      trackGame(msg);

      // Human plays WHITE -> the AI (BLACK) must open the game
      const aiOpens =
        msg.type === "new_game" &&
        msg.ok &&
        game.mode === "pvai" &&
        game.humanColor === "WHITE";

      // Valid, non-winning HUMAN move in pvai -> the AI answers
      const aiAnswers =
        msg.type === "move" &&
        msg.result === "OK" &&
        !msg.winner &&
        game.mode === "pvai" &&
        msg.player === game.humanColor;

      if (aiOpens || aiAnswers) {
        engine.stdin.write("AI_MOVE\n"); // stay busy until the AI replies
      } else {
        busy = false; // this was the final reply
      }
    } catch (e) {
      // not JSON, ignore
    }
  });

  ws.on("error", (error) => {
    console.error(`[#${id}] websocket error:`, error.message);
  });

  ws.on("close", () => {
    log("client disconnected");
    engine.kill(); // never leave an orphan engine behind
  });
});
