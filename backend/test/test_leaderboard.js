// The tests start backend scripts by ABSOLUTE path, so they work from any directory.
// This check runs first, so a file in the wrong folder gets a clear message.
const BACKEND = require("path").resolve(__dirname, "..");
if (!require("fs").existsSync(require("path").join(BACKEND, "db.js"))) {
  console.error(`This file must stay in backend/test/ (expected db.js in ${BACKEND}).`);
  process.exit(1);
}

// Usage:  node test_leaderboard.js
// Starts its own API on port 3101 with a temporary database, so it never
// touches gomoku.db and does not conflict with a running `node api.js`.
const path = require("path");
const fs = require("fs");
const os = require("os");
const { spawn, spawnSync } = require("child_process");

const PORT = 3101;
const URL = `http://localhost:${PORT}/api/leaderboard`;
const TEST_DB = path.join(os.tmpdir(), `gomoku_test_${process.pid}.db`);
const SECRET = "SECRET_HASH_MUST_NEVER_LEAK";

// Must be set BEFORE db.js is loaded.
process.env.GOMOKU_DB = TEST_DB;
const db = require("../db");
const { computeScore, recordGame } = require("../games");

// ---------- helpers ----------
function check(cond, what, got) {
  if (!cond) throw new Error(`expected ${what}, got ${JSON.stringify(got)}`);
}

function reset() {
  db.exec("DELETE FROM games; DELETE FROM users;");
}

function addUser(username) {
  return db
    .prepare("INSERT INTO users (username, avatar_url, token_hash) VALUES (?, '/avatars/1.png', ?)")
    .run(username, SECRET).lastInsertRowid;
}

// A ranked game by default; override fields to change it.
function play(userId, over = {}) {
  return recordGame({
    userId, mode: "pvai", humanColor: "BLACK", result: "loss",
    humanMoves: 30, humanCapture: 0, aiCapture: 0, ...over,
  });
}
const win25 = { result: "win", humanMoves: 25 };     // scores 1075

async function board() {
  const res = await fetch(URL);
  const text = await res.text();
  let data = null;
  try { data = JSON.parse(text); } catch (e) { /* leave null */ }
  return { status: res.status, type: res.headers.get("content-type") || "", text, data };
}
const names = (rows) => rows.map((r) => r.username);

// ---------- tests ----------
const tests = [
  // --- computeScore (pure function) ---
  ["computeScore: wins, draw and losses", async () => {
    check(computeScore({ result: "win", humanMoves: 25, humanCapture: 0 }) === 1075, "win in 25 moves = 1075", null);
    check(computeScore({ result: "win", humanMoves: 1, humanCapture: 0 }) === 1099, "win in 1 move = 1099", null);
    check(computeScore({ result: "win", humanMoves: 300, humanCapture: 0 }) === 1000, "a very long win bottoms out at 1000", null);
    check(computeScore({ result: "draw", humanMoves: 50, humanCapture: 0 }) === 500, "draw = 500", null);
    check(computeScore({ result: "loss", humanMoves: 30, humanCapture: 2 }) === 40, "loss = moves + 5*captures = 40", null);
  }],
  ["computeScore: win > draw > any loss", async () => {
    const worstWin = computeScore({ result: "win", humanMoves: 10000, humanCapture: 0 });
    const draw = computeScore({ result: "draw", humanMoves: 0, humanCapture: 0 });
    const bestLoss = computeScore({ result: "loss", humanMoves: 100000, humanCapture: 1000 });
    check(bestLoss === 499, "loss is capped at 499", bestLoss);
    check(bestLoss < draw && draw < worstWin, "loss < draw < win", [bestLoss, draw, worstWin]);
  }],

  ["computeScore: difficulty scales each result and rounds down", async () => {
    const cases = [
      [{ result: "win", humanMoves: 25, humanCapture: 0 }, [537, 806, 1075]],
      [{ result: "draw", humanMoves: 0, humanCapture: 0 }, [250, 375, 500]],
      [{ result: "loss", humanMoves: 30, humanCapture: 2 }, [20, 30, 40]],
      [{ result: "loss", humanMoves: 10000, humanCapture: 1000 }, [249, 374, 499]],
    ];
    for (const [game, expected] of cases) {
      ["easy", "medium", "hard"].forEach((difficulty, i) => {
        const score = computeScore({ ...game, difficulty });
        check(score === expected[i], `${game.result} on ${difficulty} = ${expected[i]}`, score);
      });
    }
  }],

  ["recordGame: saves difficulty and rejects invalid difficulty without changes", async () => {
    reset();
    const id = addUser("difficulty");
    for (const difficulty of ["easy", "medium", "hard"]) {
      play(id, { ...win25, difficulty });
    }
    const rows = db.prepare("SELECT difficulty, score FROM games ORDER BY id").all();
    check(JSON.stringify(rows) === JSON.stringify([
      { difficulty: "easy", score: 537 }, { difficulty: "medium", score: 806 },
      { difficulty: "hard", score: 1075 },
    ]), "saved difficulties and scaled scores", rows);
    for (const difficulty of ["invalid", "__proto__", null]) {
      let threw = false;
      try { play(id, { ...win25, difficulty }); } catch (e) { threw = true; }
      check(threw, "invalid difficulty rejected", difficulty);
    }
    const count = db.prepare("SELECT COUNT(*) AS n FROM games").get().n;
    const wins = db.prepare("SELECT wins FROM users WHERE id = ?").get(id).wins;
    check(count === 3 && wins === 3, "invalid difficulty leaves rows and counters untouched", { count, wins });
  }],

  ["database: migrates existing games without changing historical scores", async () => {
    const legacyPath = path.join(os.tmpdir(), `gomoku_legacy_${process.pid}.db`);
    const Database = require("better-sqlite3");
    const legacy = new Database(legacyPath);
    try {
      legacy.exec(`CREATE TABLE games (
        id INTEGER PRIMARY KEY, user_id INTEGER, mode TEXT, human_color TEXT,
        result TEXT, human_moves INTEGER, human_captures INTEGER,
        ai_captures INTEGER, score INTEGER, finished_at TEXT
      ); INSERT INTO games (user_id, mode, result, score) VALUES (1, 'pvai', 'win', 1075);`);
      const migrated = spawnSync(process.execPath, ["-e", `require(${JSON.stringify(path.join(BACKEND, "db.js"))}).close()`], {
        env: { ...process.env, GOMOKU_DB: legacyPath }, encoding: "utf8",
      });
      check(migrated.status === 0, "migration succeeds", migrated.stderr);
      const row = legacy.prepare("SELECT difficulty, score FROM games").get();
      check(row.difficulty === "hard" && row.score === 1075, "old game keeps score and defaults to hard", row);
    } finally {
      legacy.close();
      for (const ext of ["", "-wal", "-shm"]) fs.rmSync(legacyPath + ext, { force: true });
    }
  }],

  // --- recordGame ---
  ["recordGame: saves the game and updates the user's counters", async () => {
    reset();
    const id = addUser("counter");
    const s = play(id, win25);
    check(s === 1075, "recordGame returns the score", s);
    play(id); play(id, { humanMoves: 40 });
    play(id, { result: "draw" });
    const u = db.prepare("SELECT wins, losses, draws FROM users WHERE id = ?").get(id);
    check(u.wins === 1 && u.losses === 2 && u.draws === 1, "1 win, 2 losses, 1 draw", u);
    const n = db.prepare("SELECT COUNT(*) AS n FROM games WHERE user_id = ?").get(id).n;
    check(n === 4, "4 rows in games", n);
  }],
  ["recordGame: an invalid result is rejected and changes nothing", async () => {
    reset();
    const id = addUser("cheater");
    let threw = false;
    try { play(id, { result: "super-win" }); } catch (e) { threw = true; }
    check(threw, "an error for result 'super-win'", "no error");
    const n = db.prepare("SELECT COUNT(*) AS n FROM games").get().n;
    const u = db.prepare("SELECT wins, losses, draws FROM users WHERE id = ?").get(id);
    check(n === 0 && u.wins === 0 && u.losses === 0 && u.draws === 0, "no game row and counters untouched", { n, u });
  }],

  // --- GET /api/leaderboard ---
  ["leaderboard: no games -> 200 and []", async () => {
    reset();
    const r = await board();
    check(r.status === 200, "200", r.status);
    check(r.type.includes("application/json"), "JSON content-type", r.type);
    check(Array.isArray(r.data) && r.data.length === 0, "an empty array", r.text);
  }],

  ["leaderboard: ordered by best score, with wins and games counted", async () => {
    reset();
    const omar = addUser("omar"), lina = addUser("lina"), sara = addUser("sara");
    play(omar, win25);                                          // 1075
    play(lina, { humanMoves: 10 });                             // 10
    play(lina, { result: "win", humanMoves: 50 });              // 1050
    play(sara, { humanMoves: 30, humanCapture: 2 });            // 40
    play(sara, { humanMoves: 60, humanCapture: 1 });            // 65
    const r = await board();
    check(r.status === 200, "200", r.status);
    check(JSON.stringify(names(r.data)) === '["omar","lina","sara"]', "omar, lina, sara", names(r.data));
    const [o, l, s] = r.data;
    check(o.best_score === 1075 && o.wins === 1 && o.games === 1, "omar 1075 / 1 win / 1 game", o);
    check(l.best_score === 1050 && l.wins === 1 && l.games === 2, "lina 1050 / 1 win / 2 games", l);
    check(s.best_score === 65 && s.wins === 0 && s.games === 2, "sara 65 / 0 wins / 2 games (a player with no wins still ranks)", s);
  }],

  ["leaderboard: best game counts, not the total (a bad game cannot lower you)", async () => {
    reset();
    const a = addUser("steady"), b = addUser("grinder");
    play(a, win25);                                             // 1075, one game
    for (let i = 0; i < 20; i++) play(b, { humanMoves: 50 });   // twenty losses of 50
    const r = await board();
    check(names(r.data)[0] === "steady", "steady first", names(r.data));
    play(a, { humanMoves: 5 });                                 // a terrible game
    const r2 = await board();
    const steady = r2.data.find((x) => x.username === "steady");
    check(steady.best_score === 1075, "best score unchanged by a worse game", steady);
  }],

  ["leaderboard: all pvai games count and pvp games are not ranked", async () => {
    reset();
    const omar = addUser("omar"), ghost = addUser("ghost");
    play(omar, win25);                                          // ranked: 1075
    play(omar, { result: "win", humanMoves: 20 });  // ranked: 1080
    play(omar, { result: "win", humanMoves: 10, mode: "pvp" });     // 1090 but not vs the AI
    play(ghost, { result: "win", humanMoves: 20, mode: "pvp" });
    const r = await board();
    check(JSON.stringify(names(r.data)) === '["omar"]', "only omar (ghost has no ranked game)", names(r.data));
    check(r.data[0].best_score === 1080 && r.data[0].games === 2, "omar: 1080 from 2 ranked games", r.data[0]);
  }],

  ["leaderboard: tie-breaks (more wins first, then fewer games)", async () => {
    reset();
    const winY = addUser("winY"), winX = addUser("winX"), solo = addUser("solo");
    const tieA = addUser("tieA"), tieB = addUser("tieB");
    play(winY, win25); play(winY, { humanMoves: 10 });          // best 1075, 1 win, 2 games
    play(winX, win25); play(winX, win25);                       // best 1075, 2 wins, 2 games
    play(solo, win25);                                          // best 1075, 1 win, 1 game
    play(tieA, { humanMoves: 100, humanCapture: 20 });          // best 200, 0 wins
    play(tieA, { humanMoves: 50 });                             //   ...and a second game
    play(tieB, { humanMoves: 100, humanCapture: 20 });          // best 200, 0 wins, 1 game
    const r = await board();
    check(JSON.stringify(names(r.data)) === '["winX","solo","winY","tieB","tieA"]',
      "winX, solo, winY, tieB, tieA", names(r.data));
  }],

  ["leaderboard: only the top 10 are returned", async () => {
    reset();
    for (let i = 1; i <= 12; i++) play(addUser(`player${i}`), { humanMoves: i * 10 });   // scores 10..120
    const r = await board();
    check(r.data.length === 10, "10 rows", r.data.length);
    check(r.data[0].username === "player12" && r.data[9].username === "player3", "player12 first, player3 last", names(r.data));
    check(!names(r.data).includes("player1") && !names(r.data).includes("player2"), "the two lowest are cut", names(r.data));
  }],

  ["leaderboard: only public fields, never token_hash", async () => {
    reset();
    play(addUser("visible"), win25);
    const r = await board();
    const keys = Object.keys(r.data[0]).sort();
    check(JSON.stringify(keys) === JSON.stringify(["avatar_url", "best_score", "games", "id", "username", "wins"]),
      "exactly id, username, avatar_url, best_score, wins, games", keys);
    check(!r.text.includes(SECRET) && !r.text.includes("token"), "no token or hash anywhere in the response", r.text);
    check(typeof r.data[0].best_score === "number" && typeof r.data[0].wins === "number", "numbers, not strings", r.data[0]);
  }],

  ["topThree: uses difficulty-adjusted scores and returns the top three", async () => {
    reset();
    play(addUser("easy"), { ...win25, difficulty: "easy" });
    play(addUser("medium"), { ...win25, difficulty: "medium" });
    play(addUser("hard"), { ...win25, difficulty: "hard" });
    play(addUser("fourth"), { humanMoves: 1, difficulty: "hard" });
    const response = await fetch(`${URL}/topThree`);
    const rows = await response.json();
    check(response.status === 200, "200", response.status);
    check(JSON.stringify(names(rows)) === '["hard","medium","easy"]', "top three by adjusted score", rows);
    check(rows[0].best_score === 1075 && rows[1].best_score === 806 && rows[2].best_score === 537,
      "difficulty-adjusted scores", rows);
    const full = await board();
    check(JSON.stringify(rows) === JSON.stringify(full.data.slice(0, 3)), "same order as full leaderboard", rows);
  }],

  ["leaderboard: GET only (POST gets the JSON 404)", async () => {
    const res = await fetch(URL, { method: "POST", headers: { "Content-Type": "application/json" }, body: "{}" });
    const data = await res.json();
    check(res.status === 404 && data.error, "404 with a JSON error", [res.status, data]);
  }],
];

// ---------- run ----------
let api;
function cleanup() {
  if (api) api.kill();
  for (const ext of ["", "-wal", "-shm"]) fs.rmSync(TEST_DB + ext, { force: true });
}

function startApi() {
  return new Promise((resolve, reject) => {
    api = spawn(process.execPath, [path.join(BACKEND, "api.js")], {
      cwd: BACKEND,
      env: { ...process.env, GOMOKU_DB: TEST_DB, PORT: String(PORT) },
    });
    let log = "";
    const timer = setTimeout(() => reject(new Error("API did not start in 5s:\n" + log)), 5000);
    api.stdout.on("data", (d) => {
      log += d;
      if (!log.includes("API running")) return;
      clearTimeout(timer);
      if (!log.includes(`:${PORT}`)) {
        return reject(new Error(
          `api.js ignored the PORT variable (it started on a different port: ${log.trim()}).\n` +
          `Fix: in api.js use  const PORT = process.env.PORT || 3001;`));
      }
      resolve();
    });
    api.stderr.on("data", (d) => { log += d; });
    api.on("exit", (code) => { if (code) { clearTimeout(timer); reject(new Error(`API exited (${code}):\n${log}`)); } });
  });
}

(async () => {
  await startApi();
  let failed = 0;
  for (const [name, fn] of tests) {
    try { await fn(); console.log("PASS", name); }
    catch (e) { failed++; console.log("FAIL", name, "\n     ->", e.message); }
  }
  console.log(failed === 0 ? "\nAll leaderboard tests passed." : `\n${failed} test(s) failed.`);
  cleanup();
  process.exit(failed ? 1 : 0);
})().catch((e) => { console.error("Could not run tests:", e.message); cleanup(); process.exit(1); });
