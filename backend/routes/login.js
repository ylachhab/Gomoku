const express = require("express");
const db = require("../db");
const {
  hashToken,
  publicUser,
  passwordMatches,
  generateToken,
} = require("../auth");

const router = express.Router();

// Sign in with { username, password } and issue a new session token.
router.post("/", (req, res) => {
  const { username, password } = req.body ?? {};

  if (typeof username !== "string" || typeof password !== "string") {
    return res.status(401).json({ error: "Invalid username or password." });
  }

  const user = db
    .prepare("SELECT * FROM users WHERE username = ?")
    .get(username);

  if (!user || !passwordMatches(password, user.password_hash)) {
    return res.status(401).json({ error: "Invalid username or password." });
  }

  const newToken = generateToken();
  db.prepare("UPDATE users SET token_hash = ? WHERE id = ?").run(
    hashToken(newToken),
    user.id,
  );
  return res.json({ ...publicUser(user), token: newToken });
});

module.exports = router;
