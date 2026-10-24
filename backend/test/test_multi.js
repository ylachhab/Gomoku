// The tests start backend scripts by ABSOLUTE path, so they work from any directory.
// This check runs first, so a file in the wrong folder gets a clear message.
const BACKEND = require("path").resolve(__dirname, "..");
if (!require("fs").existsSync(require("path").join(BACKEND, "db.js"))) {
  console.error(`This file must stay in backend/test/ (expected db.js in ${BACKEND}).`);
  process.exit(1);
}

// Usage:  node test_multi.js
// Starts its OWN server.js on port 8181, so it does not clash with a running one.
// Checks that every connection has its own engine and its own state.
const WebSocket = require("ws");
const path = require("path");
const { spawn, execSync } = require("child_process");

const PORT = 8181;
let server;

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
function check(cond, what, got) {
  if (!cond) throw new Error(`expected ${what}, got ${JSON.stringify(got)}`);
}

// PIDs of the Gomoku engines started by OUR server (children of the server process)
function engines() {
  const out = execSync(`pgrep -P ${server.pid} -x Gomoku || true`).toString().trim();
  return out ? out.split("\n").map(Number) : [];
}

const openClients = [];

function connect() {
  return new Promise((resolve, reject) => {
    const ws = new WebSocket(`ws://localhost:${PORT}`);
    const queue = [];
    let waiter = null;
    ws.on("message", (d) => {
      let m;
      try { m = JSON.parse(d.toString()); } catch (e) { m = { type: "__not_json", raw: d.toString() }; }
      if (waiter) { const w = waiter; waiter = null; w(m); } else queue.push(m);
    });
    const client = {
      ws,
      send: (o) => ws.send(JSON.stringify(o)),
      next: (ms = 3000) => queue.length
        ? Promise.resolve(queue.shift())
        : new Promise((res, rej) => {
            const t = setTimeout(() => { waiter = null; rej(new Error("timeout: no message received")); }, ms);
            waiter = (m) => { clearTimeout(t); res(m); };
          }),
      async silence(ms) {
        let m;
        try { m = await client.next(ms); } catch (e) { return; }
        throw new Error("unexpected message: " + JSON.stringify(m));
      },
      close: () => ws.close(),
    };
    openClients.push(ws);
    ws.on("open", () => resolve(client));
    ws.on("error", reject);
  });
}

async function newGame(c, mode, humanColor) {
  c.send({ type: "new_game", mode, humanColor });
  const m = await c.next();
  check(m.type === "new_game" && m.ok === true, "new_game ok", m);
}
const isMove = (m, player, x, y) =>
  m.type === "move" && m.player === player && m.result === "OK" && (x === undefined || (m.x === x && m.y === y));

const tests = [
  ["two clients, two different games, SAME cell: no interference", async () => {
    const A = await connect(), B = await connect();
    await newGame(A, "pvai", "black");
    await newGame(B, "pvp", "black");
    A.send({ type: "move", x: 9, y: 9 });
    const a1 = await A.next();
    check(isMove(a1, "BLACK", 9, 9), "A: BLACK OK at 9,9", a1);
    const a2 = await A.next();
    check(isMove(a2, "WHITE") && typeof a2.timeMs === "number", "A: AI answers as WHITE", a2);
    B.send({ type: "move", x: 9, y: 9 });          // same cell, but B has its own board
    const b1 = await B.next();
    check(isMove(b1, "BLACK", 9, 9), "B: BLACK OK at 9,9 (not OCCUPIED)", b1);
    B.send({ type: "move", x: 9, y: 10 });
    const b2 = await B.next();
    check(isMove(b2, "WHITE", 9, 10), "B: WHITE OK (pvp, no AI)", b2);
    await A.silence(400); await B.silence(400);    // nothing leaked to the other client
    A.close(); B.close();
  }],

  ["busy is per connection: B is not blocked while A's AI is thinking", async () => {
    const A = await connect(), B = await connect();
    await newGame(A, "pvai", "black");
    await newGame(B, "pvp", "black");
    A.send({ type: "move", x: 9, y: 9 });          // A's AI now thinks for ~450 ms
    B.send({ type: "move", x: 5, y: 5 });
    const b1 = await B.next();                     // B answers in a few ms, long before A's AI
    check(isMove(b1, "BLACK", 5, 5), "B: BLACK OK at 5,5 (not BUSY)", b1);
    B.send({ type: "move", x: 5, y: 6 });          // still while A's AI is thinking
    const b2 = await B.next();
    check(isMove(b2, "WHITE", 5, 6), "B: WHITE OK at 5,6 (not BUSY)", b2);
    const a1 = await A.next(), a2 = await A.next();
    check(isMove(a1, "BLACK", 9, 9) && isMove(a2, "WHITE") && a2.timeMs > 100, "A: its move, then the (slow) AI answer", [a1, a2]);
    await A.silence(300); await B.silence(300);
  }],

  ["each connection has its own engine, and closing kills it", async () => {
    check(engines().length === 0, "no engines before anyone connects", engines());
    const A = await connect(); await sleep(300);
    check(engines().length === 1, "1 engine after the first client", engines());
    const B = await connect(); await sleep(300);
    check(engines().length === 2, "2 engines after the second client", engines());
    A.close(); await sleep(500);
    check(engines().length === 1, "1 engine after A closes", engines());
    B.close(); await sleep(500);
    check(engines().length === 0, "0 engines after B closes (no orphans)", engines());
  }],

  ["engine crash -> ENGINE_DOWN for that client only; server and others survive", async () => {
    const before = engines();
    const A = await connect(); await sleep(300);
    const pid = engines().find((p) => !before.includes(p));
    const B = await connect(); await sleep(300);
    check(pid, "to find A's engine pid", engines());
    process.kill(pid, "SIGKILL");                   // simulate a crash
    const e = await A.next();
    check(e.type === "error" && e.code === "ENGINE_DOWN", "ENGINE_DOWN pushed to A", e);
    A.send({ type: "new_game", mode: "pvp", humanColor: "black" });
    const e2 = await A.next();
    check(e2.type === "error" && e2.code === "ENGINE_DOWN", "A's next command also gets ENGINE_DOWN (no crash)", e2);
    await newGame(B, "pvp", "black");               // B is unaffected
    B.send({ type: "move", x: 9, y: 9 });
    const b = await B.next();
    check(isMove(b, "BLACK", 9, 9), "B still plays normally", b);
    const C = await connect();                      // and the server accepts new clients
    await newGame(C, "pvp", "black");
    A.close(); B.close(); C.close();
    await sleep(400);
  }],
];

(async () => {
  const TEST_DB = require("path").join(require("os").tmpdir(), `gomoku_multi_${process.pid}.db`);
  server = spawn(process.execPath, [path.join(BACKEND, "server.js")], { cwd: BACKEND, env: { ...process.env, WS_PORT: String(PORT), GOMOKU_DB: TEST_DB } });
  let log = "";
  server.stdout.on("data", (d) => { log += d; });
  server.stderr.on("data", (d) => { log += d; });
  for (let i = 0; i < 50 && !log.includes("listening"); i++) await sleep(100);
  if (!log.includes("listening")) { console.error("Server did not start:\n" + log); server.kill(); process.exit(1); }

  let failed = 0;
  for (const [name, fn] of tests) {
    try { await fn(); console.log("PASS", name); }
    catch (e) { failed++; console.log("FAIL", name, "\n     ->", e.message); }
    openClients.splice(0).forEach((w) => w.close());   // never leave sockets (and engines) behind
    await sleep(500);
  }
  const alive = server.exitCode === null;
  console.log(alive ? "server still running at the end" : "SERVER DIED during the tests");
  console.log(failed === 0 && alive ? "\nAll multi-client tests passed." : `\n${failed} test(s) failed.`);
  server.kill();
  for (const ext of ["", "-wal", "-shm"]) require("fs").rmSync(TEST_DB + ext, { force: true });
  process.exit(failed || !alive ? 1 : 0);
})();
