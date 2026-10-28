const express = require("express");
const db = require("../db");

const router = express.Router();

router.get("/", (req, res) => {
  const rows = db
    .prepare(
      `
        SELECT user.id, user.username, user.avatar_url,
            MAX(game.score) AS best_score,
            sum(game.result = 'win') AS wins,
            COUNT(*) AS games
        FROM games game JOIN users user ON user.id = game.user_id
        WHERE game.mode = 'pvai'
        GROUP BY user.id
        ORDER BY best_score DESC, wins DESC, games ASC
        LIMIT 10
    `,
    )
    .all();

  return res.json(rows);
});

router.get("/topThree", (req, res) => {
  const rows = db
    .prepare(
      `
        SELECT user.id, user.username, user.avatar_url,
            MAX(game.score) AS best_score,
            sum(game.result = 'win') AS wins,
            COUNT(*) AS games
        FROM games game JOIN users user ON user.id = game.user_id
        WHERE game.mode = 'pvai'
        GROUP BY user.id
        ORDER BY best_score DESC, wins DESC, games ASC
        LIMIT 3
    `,
    )
    .all();

  return res.json(rows);
});

module.exports = router;
