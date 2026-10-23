const Database = require("better-sqlite3");
const path = require("path");

const db = new Database(
  path.join(__dirname, "gomoku.db")
);

db.pragma("journal_mode = WAL");

db.exec(`
  CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    username TEXT NOT NULL UNIQUE COLLATE NOCASE,
    avatar_url TEXT,
    background TEXT,
    token_hash TEXT,
    -- theme TEXT NOT NULL DEFAULT 'dark'
    --   CHECK (theme IN ('dark', 'light')),
    wins INTEGER NOT NULL DEFAULT 0,
    losses INTEGER NOT NULL DEFAULT 0,
    draws INTEGER NOT NULL DEFAULT 0,
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
  );
`);

// Verify the database structure
// node -e "const db = require('./db'); console.table(db.prepare('PRAGMA table_info(users)').all());"

// Get a user by ID
// node -e "const db = require('./db'); console.table(db.prepare('SELECT * FROM users WHERE id = ?').get(1));"

module.exports = db;