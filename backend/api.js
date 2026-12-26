const express = require("express");
const path = require("path");

const usersRouter = require("./routes/users");
const loginRouter = require("./routes/login");
const logoutRouter = require("./routes/logout");
const leaderboardRouter = require("./routes/leaderboard");

const app = express();
const PORT = process.env.PORT || 3001;

const hosted = process.argv.includes("--hosted");
if (!hosted) {
  app.use(require("cors")({ origin: "http://localhost:5173" }));
}

// Read JSON request bodies
app.use(express.json({ limit: "16kb" }));

// Register user routes
app.use("/api/users", usersRouter);
app.use("/api/login", loginRouter);
app.use("/api/logout", logoutRouter);
app.use("/api/leaderboard", leaderboardRouter);

if (hosted) {
  const dist = path.resolve(__dirname, "../frontend/dist");
  app.get("/healthz", (req, res) => res.send("ok"));
  // Only Vite's hashed URLs can be cached permanently. Keep HTML revalidating.
  app.use("/assets", express.static(path.join(dist, "assets"), {
    immutable: true, maxAge: "1y",
  }));
  const variants = require(path.join(dist, "image-variants.json"));
  app.get(/\.png$/, (req, res, next) => {
    res.vary("Accept");
    res.set("Cache-Control", "public, max-age=86400");
    const variant = variants[req.path];
    if (variant && req.accepts(["png", "webp"]) === "webp") {
      return res.sendFile(variant, { root: dist });
    }
    next();
  });
  app.use(express.static(dist));
  // Serve browser routes on reload, preserving real 404s for missing APIs and assets.
  app.get(["/", "/rules", "/home", "/settings", "/leaderboard", "/play"],
    (req, res) => res.sendFile(path.join(dist, "index.html")));
}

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

const server = require("node:http").createServer(app);
if (hosted) require("./server")(server);
server.listen(PORT, hosted ? "0.0.0.0" : "localhost", () => {
  console.log("Gomoku listening on port", PORT);
});
