// The tests start backend scripts by ABSOLUTE path, so they work from any directory.
// This check runs first, so a file in the wrong folder gets a clear message.
const BACKEND = require("path").resolve(__dirname, "..");
if (!require("fs").existsSync(require("path").join(BACKEND, "db.js"))) {
  console.error(`This file must stay in backend/test/ (expected db.js in ${BACKEND}).`);
  process.exit(1);
}

// Usage:  node test_record.js
// Checks that the WebSocket server identifies the player and records results.
// Starts its OWN servers and a temporary database (never touches gomoku.db):
//   port 8182: server with a FAKE engine (mock_engine.js)  -> predictable wins/losses
//   port 8183: server with the REAL Gomoku engine           -> one end-to-end test
// ---- What these tests expect from YOUR server.js (change here if yours differs) ----
// error code sent when new_game has a userId/token that does not check out
const AUTH_ERROR_CODE = process.env.AUTH_ERROR_CODE || "AUTH_FAILED";    // (the reference server.js used "INVALID_TOKEN")
// message sent to the browser after a finished game was saved: { type, result, score }
// Set it to "" (empty) if your server saves the game but sends the browser NO message:
// the tests then check the database only.   RECORDED_TYPE= node test/test_record.js
const RECORDED_TYPE = (process.env.RECORDED_TYPE ?? "game_recorded").replace(/^none$/, "");
// server.js must also read these environment variables (see the checks below):
//   WS_PORT   -> the port to listen on
//   GOMOKU_DB -> the database file (db.js)
//   GOMOKU_BIN-> the engine program to start (default ../Gomoku); the tests plug in mock_engine.js

const WebSocket = require("ws");
const path = require("path");
const fs = require("fs");
const os = require("os");
const { spawn } = require("child_process");

const MOCK_PORT = 8182, REAL_PORT = 8183;
const TEST_DB = path.join(os.tmpdir(), `gomoku_record_${process.pid}.db`);

process.env.GOMOKU_DB = TEST_DB;            // must be set BEFORE db.js is loaded
const db = require("../db");
const { generateToken, hashToken } = require("../auth");

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
function check(cond, what, got) {
  if (!cond) throw new Error(`expected ${what}, got ${JSON.stringify(got)}`);
}

// ---------- database helpers ----------
function reset() { db.exec("DELETE FROM games; DELETE FROM users;"); }
function addUser(username) {
  const token = generateToken();
  const id = Number(db
    .prepare("INSERT INTO users (username, avatar_url, token_hash) VALUES (?, '/avatars/1.png', ?)")
    .run(username, hashToken(token)).lastInsertRowid);
  return { id, token };
}
const games = () => db.prepare("SELECT * FROM games ORDER BY id").all();
const counters = (id) => db.prepare("SELECT wins, losses, draws FROM users WHERE id = ?").get(id);

// ---------- websocket client ----------
const openSockets = [];
function connect(port) {
  return new Promise((resolve, reject) => {
    const ws = new WebSocket(`ws://localhost:${port}`);
    const queue = [];
    let waiter = null;
    ws.on("message", (d) => {
      let m;
      try { m = JSON.parse(d.toString()); } catch (e) { m = { type: "__not_json", raw: d.toString() }; }
      if (waiter) { const w = waiter; waiter = null; w(m); } else queue.push(m);
    });
    const c = {
      send: (o) => ws.send(JSON.stringify(o)),
      next: (ms = 3000) => queue.length
        ? Promise.resolve(queue.shift())
        : new Promise((res, rej) => {
            const t = setTimeout(() => { waiter = null; rej(new Error("timeout: no message received")); }, ms);
            waiter = (m) => { clearTimeout(t); res(m); };
          }),
      async silence(ms) {
        let m;
        try { m = await c.next(ms); } catch (e) { return; }
        throw new Error("unexpected message: " + JSON.stringify(m));
      },
      close: () => ws.close(),
    };
    openSockets.push(ws);
    ws.on("open", () => resolve(c));
    ws.on("error", reject);
  });
}

async function newGame(c, fields) {
  c.send({ type: "new_game", ...fields });
  const m = await c.next();
  check(m.type === "new_game" && m.ok === true, "new_game ok", m);
}

// Human plays (x,y). In pvai the server then makes the AI answer, unless the game just ended.
async function humanMove(c, x, y) {
  c.send({ type: "move", x, y });
  const human = await c.next(5000);
  check(human.type === "move" && human.result !== "OCCUPIED", "an accepted human move", human);
  let ai = null;
  if (human.result === "OK" && !human.winner) ai = await c.next(5000);
  return { human, ai };
}

// Called right after the game ended. Returns the "recorded" message, or null when none is expected.
async function recorded(c) {
  if (!RECORDED_TYPE) {                                   // database-only mode
    for (let i = 0; i < 30 && games().length === 0; i++) await sleep(100);
    return null;
  }
  try {
    return await c.next(3000);
  } catch (e) {
    const rows = games().length;
    throw new Error(
      `no "${RECORDED_TYPE}" message arrived after the game ended. ` +
      (rows > 0
        ? `The game WAS saved (${rows} row in the games table), so the server just sends no message: ` +
          `either send { type: "${RECORDED_TYPE}", result, score } to the browser, or run the tests with RECORDED_TYPE= (empty).`
        : `Nothing was saved either (0 rows in the games table): the server did not record the game.`));
  }
}
// message checks only apply when a message is expected
const msgOk = (rec, cond) => !RECORDED_TYPE || (rec && rec.type === RECORDED_TYPE && cond);

const user = (u, extra = {}) => ({ userId: u.id, token: u.token, ...extra });

// ---------- tests with the FAKE engine ----------
const mockTests = [
  ["human wins -> recorded: win, 5 moves, score 1095, counters updated", async () => {
    reset();
    const u = addUser("hwin");
    const c = await connect(MOCK_PORT);
    await newGame(c, user(u, { mode: "pvai", humanColor: "black" }));
    for (let i = 0; i < 5; i++) await humanMove(c, 9, 9 + i);        // five in column 9
    const rec = await recorded(c);
    check(msgOk(rec, rec && rec.result === "win" && rec.score === 1095), "a recorded message: win, score 1095", rec);
    const rows = games();
    check(rows.length === 1, "1 game row", rows);
    const g = rows[0];
    check(g.user_id === u.id && g.mode === "pvai" && g.human_color === "BLACK" && g.result === "win" &&
          g.human_moves === 5 && g.score === 1095, "the right row", g);
    check(g.human_captures === 2 && g.ai_captures === 1, "captures: BLACK 4 stones -> 2 pairs, WHITE 2 -> 1", g);
    const k = counters(u.id);
    check(k.wins === 1 && k.losses === 0 && k.draws === 0, "wins = 1", k);
  }],

  ["difficulty from new_game is saved and used in the recorded score", async () => {
    for (const [difficulty, expectedScore] of [["easy", 547], ["medium", 821], ["hard", 1095]]) {
      reset();
      const u = addUser(`winner_${difficulty}`);
      const c = await connect(MOCK_PORT);
      await newGame(c, user(u, { mode: "pvai", difficulty }));
      for (let i = 0; i < 5; i++) await humanMove(c, 9, 9 + i);
      const rec = await recorded(c);
      check(msgOk(rec, rec && rec.score === expectedScore), "scaled recorded score", rec);
      const g = games()[0];
      check(g.difficulty === difficulty && g.score === expectedScore,
        "selected difficulty and adjusted score persisted", g);
      c.close();
    }
  }],

  ["AI wins (human BLACK) -> recorded: loss, 5 moves, score 15", async () => {
    reset();
    const u = addUser("hlose");
    const c = await connect(MOCK_PORT);
    await newGame(c, user(u, { mode: "pvai", humanColor: "black" }));
    let last;
    for (const x of [10, 12, 14, 16, 18]) last = await humanMove(c, x, 0);   // harmless moves
    check(last.ai && last.ai.winner === "WHITE", "the AI (WHITE) wins on its 5th move", last);
    const rec = await recorded(c);
    check(msgOk(rec, rec && rec.result === "loss" && rec.score === 15), "a recorded message: loss, score 15", rec);
    const g = games()[0];
    check(g.result === "loss" && g.human_moves === 5 && g.human_captures === 2 && g.ai_captures === 1 && g.score === 15,
      "loss: 5 moves + 5*2 pairs = 15", g);
    check(counters(u.id).losses === 1, "losses = 1", counters(u.id));
  }],

  ["human is WHITE: AI opens, AI wins -> captures are mapped to the right color", async () => {
    reset();
    const u = addUser("white");
    const c = await connect(MOCK_PORT);
    await newGame(c, user(u, { mode: "pvai", humanColor: "white" }));
    const opening = await c.next();
    check(opening.type === "move" && opening.player === "BLACK", "the AI (BLACK) opens", opening);
    let last;
    for (const x of [10, 12, 14, 16]) last = await humanMove(c, x, 0);        // 4 human moves
    check(last.ai && last.ai.winner === "BLACK", "the AI (BLACK) wins on its 5th move", last);
    const rec = await recorded(c);
    check(msgOk(rec, rec && rec.result === "loss"), "a recorded message: loss", rec);
    const g = games()[0];
    check(g.human_color === "WHITE" && g.human_moves === 4, "WHITE, 4 human moves", g);
    check(g.human_captures === 1 && g.ai_captures === 2, "WHITE captured 2 stones = 1 pair, BLACK 4 = 2 pairs", g);
    check(g.score === 9, "score = 4 + 5*1 = 9", g);
  }],

  ["pvai: five hints per game, sixth rejected, invalid reset does not refill", async () => {
    const c = await connect(MOCK_PORT);
    await newGame(c, { mode: "pvai", difficulty: "easy" });
    for (let remaining = 4; remaining >= 0; remaining--) {
      c.send({ type: "hint" });
      const msg = await c.next();
      check(msg.type === "suggest" && msg.hintsRemaining === remaining,
        `successful hint with ${remaining} remaining`, msg);
    }
    c.send({ type: "hint" });
    const exhausted = await c.next();
    check(exhausted.code === "HINT_LIMIT_REACHED", "sixth hint refused", exhausted);
    c.send({ type: "new_game", mode: "pvai", difficulty: "invalid" });
    check((await c.next()).type === "error", "invalid new_game refused", null);
    c.send({ type: "hint" });
    check((await c.next()).code === "HINT_LIMIT_REACHED", "invalid reset does not refill hints", null);

    // Exhausting hints must not block normal play.
    await humanMove(c, 9, 9);
    const other = await connect(MOCK_PORT);
    await newGame(other, { mode: "pvai", humanColor: "white" });
    check((await other.next()).player === "BLACK", "AI opens for human WHITE", null);
    other.send({ type: "hint" });
    const independent = await other.next();
    check(independent.player === "WHITE" && independent.hintsRemaining === 4,
      "other connection has its own allowance", independent);

    await newGame(c, { mode: "pvai" });
    c.send({ type: "hint" });
    const fresh = await c.next();
    check(fresh.type === "suggest" && fresh.hintsRemaining === 4, "new game restores five hints", fresh);
  }],

  ["pvp: hints remain unlimited", async () => {
    const c = await connect(MOCK_PORT);
    await newGame(c, { mode: "pvp" });
    for (let i = 0; i < 6; i++) {
      c.send({ type: "hint" });
      const msg = await c.next();
      check(msg.type === "suggest" && msg.hintsRemaining === undefined, "pvp hint without limit", msg);
    }
  }],

  ["a suggestion during the game -> game is still recorded", async () => {
    reset();
    const u = addUser("helped");
    const c = await connect(MOCK_PORT);
    await newGame(c, user(u, { mode: "pvai", humanColor: "black" }));
    await humanMove(c, 9, 9);
    c.send({ type: "hint" });
    const s = await c.next();
    check(s.type === "suggest", "a suggestion", s);
    for (let i = 1; i < 5; i++) await humanMove(c, 9, 9 + i);
    const rec = await recorded(c);
    check(msgOk(rec, rec && rec.result === "win"), "a recorded win after a hint", rec);
    check(games().length === 1 && games()[0].score === 1095, "game saved with its score", games());
  }],

  ["pvp game of a logged-in user -> nothing recorded", async () => {
    reset();
    const u = addUser("hotseat");
    const c = await connect(MOCK_PORT);
    await newGame(c, user(u, { mode: "pvp", humanColor: "black" }));
    const seq = [[9, 9], [0, 0], [9, 10], [0, 2], [9, 11], [0, 4], [9, 12], [0, 6], [9, 13]];
    let last;
    for (const [x, y] of seq) { c.send({ type: "move", x, y }); last = await c.next(); }
    check(last.winner === "BLACK", "BLACK wins the pvp game", last);
    await c.silence(400);                                  // no game_recorded
    check(games().length === 0, "no game row", games());
    check(counters(u.id).wins === 0, "no counter change", counters(u.id));
  }],

  ["guest (no credentials) -> the game works, nothing recorded", async () => {
    reset();
    const c = await connect(MOCK_PORT);
    await newGame(c, { mode: "pvai", humanColor: "black" });
    for (let i = 0; i < 5; i++) await humanMove(c, 9, 9 + i);
    await c.silence(400);
    check(games().length === 0, "no game row", games());
  }],

  ["bad credentials -> auth error, and the connection is not stuck", async () => {
    reset();
    const a = addUser("alice"), b = addUser("bob");
    const c = await connect(MOCK_PORT);
    const bad = [
      ["wrong token",            { userId: a.id, token: "0".repeat(64) }],
      ["another user's token",   { userId: a.id, token: b.token }],
      ["unknown user id",        { userId: 99999, token: a.token }],
      ["userId without token",   { userId: a.id }],
      ["token without userId",   { token: a.token }],
      ["userId is not a number", { userId: "1", token: a.token }],
    ];
    for (const [label, creds] of bad) {
      c.send({ type: "new_game", mode: "pvai", humanColor: "black", ...creds });
      const e = await c.next();
      check(e.type === "error" && e.code === AUTH_ERROR_CODE, `${AUTH_ERROR_CODE} for: ${label}`, e);
    }
    await newGame(c, user(a, { mode: "pvai", humanColor: "black" }));     // still works afterwards
  }],

  ["abandoned game (new game / disconnect) -> nothing recorded", async () => {
    reset();
    const u = addUser("quitter");
    const c = await connect(MOCK_PORT);
    await newGame(c, user(u, { mode: "pvai", humanColor: "black" }));
    await humanMove(c, 9, 9); await humanMove(c, 9, 10);
    await newGame(c, user(u, { mode: "pvai", humanColor: "black" }));      // starts over
    await humanMove(c, 9, 9);
    c.close();
    await sleep(400);
    check(games().length === 0, "no game row", games());
  }],

  ["a finished game is recorded only once", async () => {
    reset();
    const u = addUser("once");
    const c = await connect(MOCK_PORT);
    await newGame(c, user(u, { mode: "pvai", humanColor: "black" }));
    for (let i = 0; i < 5; i++) await humanMove(c, 9, 9 + i);
    const rec = await recorded(c);
    check(msgOk(rec, true), "a recorded message", rec);
    c.send({ type: "move", x: 5, y: 5 });                                  // after the end
    const e = await c.next();
    check(e.type === "error" && e.code === "GAME_OVER", "GAME_OVER error", e);
    await c.silence(300);
    check(games().length === 1 && counters(u.id).wins === 1, "still 1 row, wins = 1", [games().length, counters(u.id)]);
  }],
];

// ---------- one test with the REAL engine ----------
const realTests = [
  ["REAL engine: a passive human loses to the AI and the loss is recorded", async () => {
    reset();
    const u = addUser("realloser");
    const c = await connect(REAL_PORT);
    await newGame(c, user(u, { mode: "pvai", humanColor: "black" }));
    let ended = false, rec = null;
    // Harmless, spaced-out human stones: columns 0 and 18, every other row (20 cells).
    // The real AI is time-limited, so how long it needs varies: allow up to 20 moves.
    const cells = [];
    for (const x of [0, 18]) for (let y = 0; y < 19; y += 2) cells.push([x, y]);
    for (const [x, y] of cells) {
      if (ended) break;
      c.send({ type: "move", x, y });                                      // spaced stones on the edges
      const h = await c.next(5000);
      if (h.result === "OCCUPIED") continue;                               // the AI took that cell
      check(h.type === "move", "a move reply", h);
      // The engine can confirm the AI's win ON the human's move (a five the human
      // could have broken but did not). Both endings must be recorded.
      if (h.winner) { check(h.winner === "WHITE", "the AI is the winner", h); ended = true; rec = await recorded(c); break; }
      check(h.result === "OK", "an accepted human move", h);
      const a = await c.next(5000);
      check(a.type === "move" && a.player === "WHITE", "the AI answers", a);
      if (a.winner) { ended = true; rec = await recorded(c); }
    }
    check(ended, "the AI to win within 20 passive moves", null);
    check(msgOk(rec, rec && rec.result === "loss"), "a recorded message: loss", rec);
    const g = games()[0];
    check(g.mode === "pvai" && g.result === "loss" && g.human_moves >= 3 && g.human_moves <= 20, "a loss in 3..20 moves", g);
    check(g.score === g.human_moves + 5 * g.human_captures, "score = moves + 5*captures", g);
    check(counters(u.id).losses === 1, "losses = 1", counters(u.id));
  }],
];

// ---------- run ----------
const servers = [];
function startServer(port, extraEnv) {
  return new Promise((resolve, reject) => {
    const s = spawn(process.execPath, [path.join(BACKEND, "server.js")], {
      cwd: BACKEND,
      env: { ...process.env, GOMOKU_DB: TEST_DB, WS_PORT: String(port), ...extraEnv },
    });
    servers.push(s);
    let log = "";
    const timer = setTimeout(() => reject(new Error(`server on ${port} did not start:\n${log}`)), 5000);
    const onData = (d) => { log += d; if (log.includes("listening")) { clearTimeout(timer); resolve(); } };
    s.stdout.on("data", onData);
    s.stderr.on("data", (d) => { log += d; });
    s.on("exit", (code) => { if (code) { clearTimeout(timer); reject(new Error(`server exited (${code}):\n${log}`)); } });
  });
}

function cleanup() {
  servers.forEach((s) => s.kill());
  for (const ext of ["", "-wal", "-shm"]) fs.rmSync(TEST_DB + ext, { force: true });
}

async function runAll(list) {
  let failed = 0;
  for (const [name, fn] of list) {
    try { await fn(); console.log("PASS", name); }
    catch (e) { failed++; console.log("FAIL", name, "\n     ->", e.message); }
    openSockets.splice(0).forEach((w) => w.close());
    await sleep(300);
  }
  return failed;
}

// The fake engine plays down column 0 with timeMs ~1. If the AI answers anywhere else, the
// server ignored GOMOKU_BIN and started the real engine: say so instead of failing randomly.
async function preflight() {
  const c = await connect(MOCK_PORT);
  await newGame(c, { mode: "pvai", humanColor: "black" });
  c.send({ type: "move", x: 9, y: 9 });
  await c.next();
  const ai = await c.next(5000);
  openSockets.splice(0).forEach((w) => w.close());
  if (!(ai.type === "move" && ai.x === 0 && ai.y === 0 && ai.timeMs < 100)) {
    throw new Error(
      "The server on port " + MOCK_PORT + " is NOT using mock_engine.js (the AI answered " + JSON.stringify({ x: ai.x, y: ai.y, timeMs: ai.timeMs }) + ").\n" +
      "In server.js read the engine path from the environment:\n" +
      "    const ENGINE_PATH = process.env.GOMOKU_BIN || path.join(__dirname, \"..\", \"Gomoku\");\n" +
      "    const engine = spawn(ENGINE_PATH);");
  }
}

(async () => {
  fs.chmodSync(path.join(__dirname, "mock_engine.js"), 0o755);
  await startServer(MOCK_PORT, {
    GOMOKU_BIN: path.join(__dirname, "mock_engine.js"),
    MOCK_CAPTURES_BLACK: "4", MOCK_CAPTURES_WHITE: "2",
  });
  await startServer(REAL_PORT, {});
  await preflight();
  const failed = (await runAll(mockTests)) + (await runAll(realTests));
  console.log(failed === 0 ? "\nAll recording tests passed." : `\n${failed} test(s) failed.`);
  cleanup();
  process.exit(failed ? 1 : 0);
})().catch((e) => { console.error("Could not run tests:", e.message); cleanup(); process.exit(1); });
