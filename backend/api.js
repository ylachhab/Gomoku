const express = require("express");
const cors = require("cors");

const usersRouter = require("./routes/users");
const loginRouter = require("./routes/login");
const logoutRouter = require("./routes/logout");
const leaderboardRouter = require("./routes/leaderboard");

const app = express();
const PORT = process.env.PORT || 3001;

// Allow requests from React frontend
app.use(cors({
  origin: "http://localhost:5173"
}));

// Read JSON request bodies
app.use(express.json({ limit: "16kb" }));

// Register user routes
app.use("/api/users", usersRouter);
app.use("/api/login", loginRouter);
app.use("/api/logout", logoutRouter);
app.use("/api/leaderboard", leaderboardRouter);

app.use((req, res) => {
  res.status(404).json({ error: "Not found" });
});

// Any error -> JSON, never an HTML page with a stack trace
app.use((err, req, res, next) => {
  if (err.type === "entity.parse.failed")
    return res.status(400).json({ error: "Malformed JSON." });
  if (err.type === "entity.too.large")
    return res.status(413).json({ error: "Request body too large." });
  console.error(err);
  return res.status(500).json({ error: "Server error" });
});

// Start server
app.listen(PORT, (error) => {
  if (error) {
    console.error(`API failed to start: ${error.message}`);
    process.exitCode = 1;
    return;
  }
  console.log(`API running on http://localhost:${PORT}`);
});
