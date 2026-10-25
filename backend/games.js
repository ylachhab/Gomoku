const db = require("./db");

function computeScore({ result, humanMoves, humanCapture }) {
  if (result === "win") return 1000 + Math.max(0, 100 - humanMoves);
  if (result === "draw") return 500;
  return Math.min(humanMoves + 5 * humanCapture, 499);
}

const insertGame = db.prepare(`
  INSERT INTO games (user_id, mode, human_color, result, human_moves, human_captures, ai_captures, assisted, score)
  VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)
`);
const bump = { win: "wins", loss: "losses", draw: "draws" };

const recordGame = db.transaction((game) => {
  const score = computeScore(game);
  insertGame.run(
    game.userId,
    game.mode,
    game.humanColor,
    game.result,
    game.humanMoves,
    game.humanCapture,
    game.aiCapture,
    game.assisted ? 1 : 0,
    score,
  );
  db.prepare(
    `UPDATE users SET ${bump[game.result]} = ${bump[game.result]} + 1 WHERE id = ?`,
  ).run(game.userId);
  return score;
});

module.exports = { computeScore, recordGame };
