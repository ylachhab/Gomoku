const express = require("express");
const db = require("../db");
const { hashToken } = require("../auth");

const router = express.Router();

router.post("/", (req, res) => {
  const authorization = req.get("Authorization") || "";
  const match = authorization.match(/^Bearer ([a-f0-9]{64})$/i);

  if (!match) {
    return res.status(401).json({ error: "Missing or invalid token" });
  }

  db.prepare("UPDATE users SET token_hash = NULL WHERE token_hash = ?").run(
    hashToken(match[1]),
  );
  return res.status(200).json({ message: "Logged out successfully" });
});

module.exports = router;
