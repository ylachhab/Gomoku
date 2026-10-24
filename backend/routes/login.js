const express = require("express");
const db = require("../db");
const { tokenMatches, publicUser } = require("../auth");

const router = express.Router();

// Check a saved session: { username, token } -> the user's profile
router.post("/", (req, res) => {
  const { username, token } = req.body ?? {};

  const user =
    typeof username === "string"
      ? db.prepare("SELECT * FROM users WHERE username = ?").get(username)
      : null;

  // Same answer for "no such user" and "wrong token"
  if (!user || !tokenMatches(token, user.token_hash)) {
    return res.status(401).json({ error: "Invalid username or token." });
  }

  return res.json(publicUser(user));
});

module.exports = router;