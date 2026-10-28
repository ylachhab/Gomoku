#!/usr/bin/env node
// A FAKE engine for tests: same protocol as Gomoku, but fully predictable.
//  - the "AI" plays down column 0: (0,0), (0,1), (0,2) ... so it makes five on its 5th move
//  - five in a row ends the game (no captures, no double-three)
//  - capture counters are constants from MOCK_CAPTURES_BLACK / MOCK_CAPTURES_WHITE (in stones)
const readline = require("readline");
const rl = readline.createInterface({ input: process.stdin });

const capsBlack = Number(process.env.MOCK_CAPTURES_BLACK || 0);
const capsWhite = Number(process.env.MOCK_CAPTURES_WHITE || 0);

let board, turn, humanColor, aiColor, pvai, aivai, gameOver, aiNext;
function reset(mode, color) {
  board = new Map();
  turn = "BLACK";
  gameOver = false;
  aiNext = 0;
  pvai = mode === "pvai";
  aivai = mode === "aivai";
  humanColor = color === "white" ? "WHITE" : "BLACK";
  aiColor = humanColor === "BLACK" ? "WHITE" : "BLACK";
}
reset("pvai", "black");

const out = (o) => console.log(JSON.stringify(o));
const err = (code, message) => out({ type: "error", code, message });
const key = (x, y) => `${x},${y}`;

function hasFive(x, y, color) {
  for (const [dx, dy] of [[1, 0], [0, 1], [1, 1], [1, -1]]) {
    let n = 1;
    for (const s of [1, -1]) {
      let cx = x + s * dx, cy = y + s * dy;
      while (board.get(key(cx, cy)) === color) { n++; cx += s * dx; cy += s * dy; }
    }
    if (n >= 5) return true;
  }
  return false;
}

function place(x, y, extra = {}) {
  const mover = turn;
  const reply = (result, winner) => out({
    type: "move", x, y, player: mover, result, winner, ...extra,
    captured: [], capturesBlack: capsBlack, capturesWhite: capsWhite,
  });
  if (board.has(key(x, y))) return reply("OCCUPIED", null);
  board.set(key(x, y), mover);
  const won = hasFive(x, y, mover);
  if (won) gameOver = true; else turn = mover === "BLACK" ? "WHITE" : "BLACK";
  reply(won ? "WIN_ALIGNMENT" : "OK", won ? mover : null);
}

rl.on("line", (line) => {
  const [cmd, a, b] = line.trim().split(/\s+/);
  if (cmd === "NEW_GAME") {
    reset(a, b);
    out({ type: "new_game", ok: true });
  } else if (cmd === "MOVE") {
    const x = Number(a), y = Number(b);
    if (!Number.isInteger(x) || !Number.isInteger(y)) return err("INVALID", "bad coordinates");
    if (gameOver) return err("GAME_OVER", "The game is over");
    if (aivai) return err("NOT_YOUR_TURN", "AI vs AI");
    if (pvai && turn !== humanColor) return err("NOT_YOUR_TURN", "AI's turn");
    place(x, y);
  } else if (cmd === "AI_MOVE") {
    if (gameOver) return err("GAME_OVER", "The game is over");
    if (!pvai && !aivai) return err("INVALID", "AI mode only");
    if (pvai && turn !== aiColor) return err("NOT_YOUR_TURN", "human's turn");
    if (aivai) {
      const x = turn === "BLACK" ? 0 : 1;
      let y = 0;
      while (board.has(key(x, y))) y++;
      setTimeout(() => place(x, y, { timeMs: 20 }), 20);
    } else {
      while (board.has(key(0, aiNext))) aiNext++;
      place(0, aiNext++, { timeMs: 1 });
    }
  } else if (cmd === "HINT") {
    if (gameOver) return err("GAME_OVER", "The game is over");
    if (aivai) return err("NOT_YOUR_TURN", "AI vs AI");
    if (pvai && turn !== humanColor) return err("NOT_YOUR_TURN", "AI's turn");
    out({ type: "suggest", x: 18, y: 18, player: turn, timeMs: 1 });
  }
});
