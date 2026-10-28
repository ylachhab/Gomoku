const assert = require("node:assert/strict");
const { spawn, spawnSync } = require("node:child_process");
const { once } = require("node:events");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const WebSocket = require("ws");

const backend = path.resolve(__dirname, "..");
const temp = fs.mkdtempSync(path.join(os.tmpdir(), "gomoku-aivai-"));
process.env.GOMOKU_DB = path.join(temp, "test.db");
const db = require("../db");
const { hashToken } = require("../auth");
const token = "a".repeat(64);
const userId = Number(db.prepare("INSERT INTO users (username, token_hash) VALUES (?, ?)")
  .run("spectator", hashToken(token)).lastInsertRowid);
const sockets = [];
let server;
let serverLog = "";

async function start(engine) {
  serverLog = "";
  server = spawn(process.execPath, [path.join(backend, "server.js")], {
    env: { ...process.env, WS_PORT: "8184", GOMOKU_BIN: engine },
  });
  await new Promise((resolve, reject) => {
    const timer = setTimeout(() => reject(new Error(serverLog)), 5000);
    server.on("error", reject);
    server.stdout.on("data", (data) => {
      serverLog += data;
      if (serverLog.includes("listening")) { clearTimeout(timer); resolve(); }
    });
    server.stderr.on("data", (data) => { serverLog += data; });
    server.on("exit", () => { clearTimeout(timer); reject(new Error(serverLog)); });
  });
}
async function stop() {
  await Promise.all(sockets.splice(0).map(async (ws) => {
    const closed = once(ws, "close");
    ws.close();
    await closed;
  }));
  if (server && server.exitCode === null) {
    const exited = once(server, "exit");
    server.kill();
    await exited;
  }
}
async function connect() {
  const ws = new WebSocket("ws://localhost:8184");
  sockets.push(ws);
  const queue = [];
  let waiter;
  ws.on("message", (data) => {
    const msg = JSON.parse(data);
    if (waiter) { const resolve = waiter; waiter = null; resolve(msg); }
    else queue.push(msg);
  });
  await once(ws, "open");
  return {
    send: (data) => ws.send(JSON.stringify(data)),
    next: (ms = 3000) => queue.length ? Promise.resolve(queue.shift()) : new Promise((resolve, reject) => {
      const timer = setTimeout(() => { waiter = null; reject(new Error("Message timeout")); }, ms);
      waiter = (msg) => { clearTimeout(timer); resolve(msg); };
    }),
  };
}
async function newGame(client, mode, extra = {}) {
  client.send({ type: "new_game", mode, difficulty: "easy", ...extra });
  assert.deepEqual(await client.next(), { type: "new_game", ok: true });
}
async function until(client, predicate) {
  for (let i = 0; i < 30; i++) {
    const msg = await client.next();
    if (predicate(msg)) return msg;
    assert.equal(msg.type, "move");
  }
  assert.fail("Expected reply not received");
}

(async () => {
  // Exercise the real engine protocol, including both AI colors and mode guards.
  const engine = path.resolve(backend, "..", "Gomoku");
  const run = spawnSync(engine, [], {
    input: "NEW_GAME aivai black easy\nAI_MOVE\nAI_MOVE\nMOVE 0 0\nHINT\nNEW_GAME pvp black easy\nAI_MOVE\n",
    encoding: "utf8", timeout: 10000,
  });
  assert.equal(run.status, 0, run.stderr);
  const replies = run.stdout.trim().split("\n").map(JSON.parse);
  assert.equal(replies[0].ok, true);
  assert.equal(replies[1].player, "BLACK");
  assert.equal(replies[2].player, "WHITE");
  assert.equal(replies[1].result, "OK");
  assert.equal(replies[2].result, "OK");
  assert.equal(replies[3].code, "NOT_YOUR_TURN");
  assert.equal(replies[4].code, "NOT_YOUR_TURN");
  assert.equal(replies[5].ok, true);
  assert.equal(replies[6].code, "INVALID");
  console.log("PASS real engine: AI colors alternate and mode guards work");

  const mock = path.join(__dirname, "mock_engine.js");
  fs.chmodSync(mock, 0o755);
  await start(mock);
  const client = await connect();
  client.send({ type: "new_game", mode: "aivai", difficulty: "invalid" });
  assert.equal((await client.next()).type, "error");
  await newGame(client, "aivai", { userId, token });
  for (let i = 0; i < 9; i++) {
    const msg = await client.next();
    assert.equal(msg.type, "move");
    assert.equal(msg.player, i % 2 ? "WHITE" : "BLACK");
    assert.equal(msg.result, i === 8 ? "WIN_ALIGNMENT" : "OK");
    assert.equal(msg.winner, i === 8 ? "BLACK" : null);
  }
  await assert.rejects(client.next(150), /Message timeout/);
  assert.equal(db.prepare("SELECT count(*) AS n FROM games").get().n, 0);
  assert.deepEqual(db.prepare("SELECT wins, losses, draws FROM users WHERE id = ?").get(userId),
    { wins: 0, losses: 0, draws: 0 });
  console.log("PASS automatic match stops at winner and leaves rankings unchanged");

  await newGame(client, "aivai");
  client.send({ type: "move", x: 9, y: 9 });
  assert.equal((await until(client, (msg) => msg.type === "error")).code, "NOT_YOUR_TURN");
  client.send({ type: "hint" });
  assert.equal((await until(client, (msg) => msg.type === "error")).code, "NOT_YOUR_TURN");
  const other = await connect();
  await newGame(other, "pvp");
  other.send({ type: "move", x: 9, y: 9 });
  assert.equal((await other.next()).player, "BLACK");
  client.send({ type: "new_game", mode: "pvp" });
  assert.equal((await until(client, (msg) => msg.type === "error")).code, "BUSY");
  console.log("PASS manual actions rejected, connections isolated, new game rejected while busy");
  await stop();

  await start(engine);
  const real = await connect();
  await newGame(real, "aivai");
  for (let i = 0; i < 4; i++) {
    const msg = await real.next();
    assert.equal(msg.type, "move");
    assert.equal(msg.result, "OK");
    assert.equal(msg.player, i % 2 ? "WHITE" : "BLACK");
    assert.equal(typeof msg.timeMs, "number");
  }
  real.send({ type: "new_game", mode: "pvp" });
  assert.equal((await until(real, (msg) => msg.type === "error")).code, "BUSY");
  console.log("PASS real WebSocket + engine: automatic moves and busy guard");
})().catch((error) => {
  console.error(error, serverLog);
  process.exitCode = 1;
}).finally(async () => {
  await stop();
  db.close();
  fs.rmSync(temp, { recursive: true, force: true });
});
