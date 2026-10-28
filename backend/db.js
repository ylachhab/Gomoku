const Database = require("better-sqlite3");
const path = require("path");

const db = new Database(
  process.env.GOMOKU_DB || path.join(__dirname, "gomoku.db"),
);

db.pragma("journal_mode = WAL");

db.exec(`
  CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    username TEXT NOT NULL UNIQUE COLLATE NOCASE,
    avatar_url TEXT,
    background TEXT,
    token_hash TEXT,
    password_hash TEXT,
    
    -- theme TEXT NOT NULL DEFAULT 'dark'
    --   CHECK (theme IN ('dark', 'light')),
    wins INTEGER NOT NULL DEFAULT 0,
    losses INTEGER NOT NULL DEFAULT 0,
    draws INTEGER NOT NULL DEFAULT 0,
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
  );
`);

db.exec(`
  CREATE TABLE IF NOT EXISTS games (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL REFERENCES users(id),
    mode TEXT NOT NULL,                 -- 'pvai' | 'pvp'
    human_color TEXT NOT NULL,
    result TEXT NOT NULL,               -- 'win' | 'loss' | 'draw'
    human_moves INTEGER NOT NULL,
    human_captures INTEGER NOT NULL,    -- pairs/stones the human captured
    ai_captures INTEGER NOT NULL,
    score INTEGER NOT NULL,
    difficulty TEXT NOT NULL DEFAULT 'hard',            -- 'easy' | 'medium' | 'hard'
    finished_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
  );
  CREATE INDEX IF NOT EXISTS idx_games_user ON games(user_id);
`);




// CREATE TABLE IF NOT EXISTS does not add columns to existing databases.
const columns = db.prepare("PRAGMA table_info(users)").all().map((c) => c.name);
if (!columns.includes("token_hash")) {
  db.exec("ALTER TABLE users ADD COLUMN token_hash TEXT");
}
if (!columns.includes("password_hash")) {
  db.exec("ALTER TABLE users ADD COLUMN password_hash TEXT");
}

// Remove hint tracking from databases created with the old schema.
const gameColumns = db.prepare("PRAGMA table_info(games)").all();
// Games recorded before difficulty was stored used the current hard-mode score.
if (!gameColumns.some((column) => column.name === "difficulty")) {
  db.exec("ALTER TABLE games ADD COLUMN difficulty TEXT NOT NULL DEFAULT 'hard'");
}
if (gameColumns.some((column) => column.name === "assisted")) {
  db.exec("ALTER TABLE games DROP COLUMN assisted");
}

// Verify the database structure
// node -e "const db = require('./db'); console.table(db.prepare('PRAGMA table_info(users)').all());"

// Get a user by ID
// node -e "const db = require('./db'); console.table(db.prepare('SELECT * FROM users WHERE id = ?').get(1));"

module.exports = db;
