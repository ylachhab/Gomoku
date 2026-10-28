const db = require("./db");

const DIFFICULTY = { easy: 0.5, medium: 0.75, hard: 1 };

function computeScore({ result, humanMoves, humanCapture, difficulty = "hard" }) {
  if (!DIFFICULTY[difficulty]) {
    throw new Error("difficulty must be easy, medium or hard");
  }

  let baseScore;
  if (result === "win") baseScore = 1000 + Math.max(0, 100 - humanMoves);
  else if (result === "draw") baseScore = 500;
  else if (result === "loss") baseScore = Math.min(humanMoves + 5 * humanCapture, 499);
  else throw new Error("result must be win, draw or loss");

  return Math.floor(baseScore * DIFFICULTY[difficulty]);
}

const insertGame = db.prepare(`
  INSERT INTO games (user_id, mode, human_color, result, human_moves, human_captures, ai_captures, score, difficulty)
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
    score,
    game.difficulty === undefined ? "hard" : game.difficulty,
  );
  db.prepare(
    `UPDATE users SET ${bump[game.result]} = ${bump[game.result]} + 1 WHERE id = ?`,
  ).run(game.userId);
  return score;
});

module.exports = { computeScore, recordGame };
