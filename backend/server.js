const { spawn } = require("child_process");
const readline = require("readline");
const WebSocket = require("ws");

// Spawn the C++ engine as a subprocess
// const engine = spawn('../engine_server');

const path = require("path");

const engine = spawn(path.join(__dirname, "..", "Gomoku"));
const engineOut = readline.createInterface({ input: engine.stdout });

engine.stderr.on("data", (data) => {
  console.error("Engine error:", data.toString());
});

engine.on("error", (error) => {
  console.error("Failed to start Gomoku:", error.message);
});

engine.on("exit", (code, signal) => {
  console.log("Gomoku exited:", { code, signal });
});

// WebSocket server for the browser to connect to
const wss = new WebSocket.Server({ port: 8080 });
console.log("WebSocket server listening on ws://localhost:8080");

let currentClient = null;
let game = { mode: null, humanColor: null };

function sendError(ws, message) {
  ws.send(JSON.stringify({ type: "error", message }));
}

wss.on("connection", (ws) => {
  console.log("Client connected");
  currentClient = ws;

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
      console.log("Received move:", data.x, data.y);
      const { x, y } = data;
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
      engine.stdin.write(`MOVE ${x} ${y}\n`);
    } else if (data.type === "new_game") {
      // NEW_GAME <mode> <humanColor>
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
      game = { mode, humanColor: humanColor.toUpperCase() };
      engine.stdin.write(`NEW_GAME ${mode} ${humanColor}\n`);
    } else {
      sendError(ws, "Unknown message type");
    }
  });

  ws.on("close", () => {
    console.log("Client disconnected");
    if (currentClient === ws) currentClient = null;
  });
});

// Relay every line the C++ engine prints back to the connected browser
engineOut.on("line", (line) => {
  console.log("Engine said:", line);
  if (currentClient && currentClient.readyState === WebSocket.OPEN) {
    currentClient.send(line);
  }

  try {
    const msg = JSON.parse(line);

    // Human plays WHITE -> the AI (BLACK) must open the game
    if (
      msg.type === "new_game" &&
      msg.ok &&
      game.mode === "pvai" &&
      game.humanColor === "WHITE"
    ) {
      engine.stdin.write("AI_MOVE\n");
    }

    // After a valid, non-winning HUMAN move in pvai -> AI answers
    if (
      msg.type === "move" &&
      msg.result === "OK" &&
      !msg.winner &&
      game.mode === "pvai" &&
      msg.player === game.humanColor
    ) {
      engine.stdin.write("AI_MOVE\n");
    }
  } catch (e) {
    // not JSON, ignore
  }
});
