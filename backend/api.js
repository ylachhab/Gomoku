const express = require("express");
const cors = require("cors");

const usersRouter = require("./routes/users");

const app = express();
const PORT = 3001;

// Allow requests from React frontend
app.use(cors({
  origin: "http://localhost:5173"
}));

// Read JSON request bodies
app.use(express.json({ limit: "16kb" }));

// Register user routes
app.use("/api/users", usersRouter);

// Start server
app.listen(PORT, () => {
  console.log(`API running on http://localhost:${PORT}`);
});