const crypto = require("crypto");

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

const MIN_PASSWORD = 8;
const MAX_PASSWORD = 25;
 
function validPassword(p) {
  return typeof p === "string" && p.length >= MIN_PASSWORD && p.length <= MAX_PASSWORD;
}

function hashPassword(password) {
  const salt = crypto.randomBytes(16);
  const hash = crypto.scryptSync(password, salt, 64);
  return `${salt.toString("hex")}:${hash.toString("hex")}`;
}

function passwordMatches(password, stored) {
  if (typeof password !== "string" || typeof stored !== "string") return false;
  const [saltHex, hashHex] = stored.split(":");
  if (!saltHex || !hashHex) return false;
  const expected = Buffer.from(hashHex, "hex");
  const actual = crypto.scryptSync(password, Buffer.from(saltHex, "hex"), expected.length);
  return crypto.timingSafeEqual(actual, expected);
}

function publicUser(row) {
  if (!row) return row;
  const { token_hash, password_hash, ...rest } = row; // eslint-disable-line no-unused-vars
  return rest;
}

module.exports = { generateToken, hashToken, tokenMatches, publicUser, validPassword, hashPassword, passwordMatches };
