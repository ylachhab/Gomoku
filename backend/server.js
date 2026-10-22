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

// true from the moment a command is sent to the engine until its final reply
// (for a human move in pva, "final" = the AI's answer). While busy, new
// commands are refused so nothing queues up behind the AI's thinking time.
let busy = false;

function sendError(ws, message, code) {
  const err = { type: "error", message };
  if (code) err.code = code;
  ws.send(JSON.stringify(err));
}

// Returns true (and tells the client) if the engine is busy.
function refuseIfBusy(ws) {
  if (!busy) return false;
  sendError(ws, "Please wait for the current action to finish", "BUSY");
  return true;
}

function toEngine(command) {
  busy = true;
  engine.stdin.write(command + "\n");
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
      if (refuseIfBusy(ws)) return;
      toEngine(`MOVE ${x} ${y}`);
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

      if (refuseIfBusy(ws)) return;

      game = { mode, humanColor: humanColor.toUpperCase() };
      toEngine(`NEW_GAME ${mode} ${humanColor}`);
    }
    else if (data.type === "hint") {
      if (refuseIfBusy(ws)) return;
      toEngine("HINT\n");
    } 
    else {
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

    const aiOpens =
      msg.type === "new_game" && msg.ok &&
      game.mode === "pvai" && game.humanColor === "WHITE";
 
    // Valid, non-winning HUMAN move in pvai -> the AI answers
    const aiAnswers =
      msg.type === "move" && msg.result === "OK" && !msg.winner &&
      game.mode === "pvai" && msg.player === game.humanColor;
 
    if (aiOpens || aiAnswers) {
      engine.stdin.write("AI_MOVE\n");   // stay busy until the AI replies
    } else {
      busy = false;                      // this was the final reply
    }
  } catch (e) {
    // not JSON, ignore
  }
});
