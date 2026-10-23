const express = require("express");
const db = require("../db");

const router = express.Router();

const ALLOWED_AVATARS = ["/avatars/1.png", "/avatars/2.png", "/avatars/3.png"];

const ALLOWED_BACKGROUNDS = [
  "/backgrounds/1.png",
  "/backgrounds/2.png",
  "/backgrounds/3.png",
];

// Create a new user
router.post("/", (req, res) => {
  const { username, avatar_url } = req.body;
  if (typeof username != "string" || !/^[a-zA-Z0-9_]{3,20}$/.test(username)) {
    return res.status(400).json({
      error: "Invalid username.",
    });
  }

  if (!ALLOWED_AVATARS.includes(avatar_url)) {
    return res.status(400).json({
      error: "Invalid avatar.",
    });
  }

  try {
    const result = db
      .prepare(
        `
        INSERT INTO users (username, avatar_url)
        VALUES (?, ?)
        `,
      )
      .run(username, avatar_url); // run returns an object with lastInsertRowid and changes changes: 1,lastInsertRowid: 5

    const user = db
      .prepare(
        `
        SELECT * FROM users WHERE id = ?
        `,
      )
      .get(result.lastInsertRowid);

    return res.status(201).json(user);
  } catch (error) {
    if (error.code?.startsWith("SQLITE_CONSTRAINT")) {
      return res.status(409).json({
        error: "Username already exists",
      });
    }
    console.error(error);

    return res.status(500).json({
      error: "Server error",
    });
  }
});

// Get a user by ID
router.get("/:id", (req, res) => {
  const id = Number(req.params.id);

  if (!Number.isSafeInteger(id) || id <= 0) {
    return res.status(400).json({
      error: "Invalid user ID",
    });
  }

  const user = db
    .prepare(
      `
      SELECT * FROM users WHERE id = ?
      `,
    )
    .get(id);

  if (!user) {
    return res.status(404).json({
      error: "User not found",
    });
  }

  return res.json(user);
});

// Update a user's avatar and background
router.patch("/:id", (req, res) => {
  const { id } = req.params;
  const { avatar_url, background } = req.body;
  const authHeader = req.headers.authorization;

  if (avatar_url !== undefined && !ALLOWED_AVATARS.includes(avatar_url)) {
    return res.status(400).json({
      error: "Invalid avatar.",
    });
  }

  if (background !== undefined && !ALLOWED_BACKGROUNDS.includes(background)) {
    return res.status(400).json({
      error: "Invalid background.",
    });
  }

  if (avatar_url === undefined && background === undefined) {
    return res.status(400).json({
      error: "No fields provided to update.",
    });
  }

  const result = db
    .prepare(
      `
    UPDATE users
    SET
      avatar_url = COALESCE(?, avatar_url),
      background = COALESCE(?, background)
    WHERE id = ?
  `,
    )
    .run(avatar_url ?? null, background ?? null, id);

  if (result.changes === 0) {
    return res.status(404).json({
      error: "User not found",
    });
  }

  const updatedUser = db
    .prepare(
      `
      SELECT * FROM users WHERE id = ?
      `,
    )
    .get(id);

  return res.json(updatedUser);
});

module.exports = router;
