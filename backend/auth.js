const crypto = require("crypto");
const db = require("./db");

// 256 random bits, shown to the user ONCE. Only its hash is stored.
function generateToken() {
  return crypto.randomBytes(32).toString("hex");
}

// SHA-256 is enough here: the token is long and random (not a human password),
// so it cannot be guessed or brute-forced.
function hashToken(token) {
  return crypto.createHash("sha256").update(token).digest("hex");
}

function tokenMatches(token, storedHash) {
  if (typeof token !== "string" || typeof storedHash !== "string") 
    return false;

  const a = Buffer.from(hashToken(token), "hex");
  const b = Buffer.from(storedHash, "hex");
  
  return a.length === b.length && crypto.timingSafeEqual(a, b);
}

function publicUser(row) {
  if (!row) return row;
  const { token_hash, ...rest } = row; // eslint-disable-line no-unused-vars
  return rest;
}

module.exports = { generateToken, hashToken, tokenMatches, publicUser };
