// Runs without a listening server; builds the engine and isolates fallback cases.
const assert = require("node:assert/strict");
const { execFileSync } = require("node:child_process");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");

const root = path.resolve(__dirname, "../..");
const temporary = fs.mkdtempSync(path.join(os.tmpdir(), "gomoku-engine-test-"));
try {
  execFileSync("make", [], { cwd: root, stdio: "inherit" });
  const binary = path.join(temporary, "test_engine_moves");
  execFileSync(process.env.CXX || "c++", [
    "-std=c++17", "-Wall", "-Wextra", "-Werror", "-O2", "-Iengine/include",
    "backend/test/test_engine_moves.cpp", "engine/src/Rules.cpp", "engine/src/AI.cpp", "-o", binary,
  ], { cwd: root, stdio: "inherit" });
  execFileSync(binary, [], { stdio: "inherit" });

  const lines = execFileSync(path.join(root, "Gomoku"), [], {
    input: "UNKNOWN\nNEW_GAME pvp black\nHINT\nMOVE 9 9\nNEW_GAME pvai white\nAI_MOVE\n",
    encoding: "utf8", timeout: 10000,
  }).trim().split("\n").map(JSON.parse);
  assert.equal(lines.length, 6);
  assert.equal(lines[0].code, "INVALID");
  assert.equal(lines[1].type, "new_game");
  assert.equal(lines[2].type, "suggest");
  assert.equal(lines[2].player, "BLACK");
  assert.equal(typeof lines[2].timeMs, "number");
  assert.equal(lines[3].result, "OK"); // HINT did not place a stone.
  assert.equal(lines[4].type, "new_game");
  assert.equal(lines[5].result, "OK");
  assert.equal(lines[5].player, "BLACK");
  assert.equal(typeof lines[5].timeMs, "number");
  console.log("All engine protocol tests passed.");
} finally {
  fs.rmSync(temporary, { recursive: true, force: true });
}
