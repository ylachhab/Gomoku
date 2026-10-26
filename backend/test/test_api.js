// Usage (api.js must be running):  node test_api.js
const BASE = process.env.API_BASE || "http://localhost:3001/api";
const password = "test-password-123";
const json = { "Content-Type": "application/json" };
const rand = Math.random().toString(36).slice(2, 8);

async function call(method, path, { body, token, headers } = {}) {
  const res = await fetch(BASE + path, {
    method,
    headers: { ...(body ? json : {}), ...(token ? { Authorization: `Bearer ${token}` } : {}), ...headers },
    body: body === undefined ? undefined : typeof body === "string" ? body : JSON.stringify(body),
  });
  let data = null;
  try { data = await res.json(); } catch (e) { /* not JSON */ }
  return { status: res.status, data };
}

function check(cond, what, got) {
  if (!cond) throw new Error(`expected ${what}, got ${JSON.stringify(got)}`);
}

let alice, bob;

const tests = [
  ["create user -> 201, token returned once, no token_hash", async () => {
    const r = await call("POST", "/users", { body: { username: `alice_${rand}`, password, avatar_url: "/avatars/1.png" } });
    check(r.status === 201, "201", r);
    check(/^[0-9a-f]{64}$/.test(r.data.token), "a 64-hex token", r.data);
    check(!("token_hash" in r.data) && !("password_hash" in r.data), "no token_hash in response", r.data);
    alice = r.data;
  }],
  ["second user", async () => {
    const r = await call("POST", "/users", { body: { username: `bob_${rand}`, password, avatar_url: "/avatars/2.png" } });
    check(r.status === 201, "201", r);
    bob = r.data;
  }],
  ["GET by id never exposes token or token_hash", async () => {
    for (const p of [`/users/${alice.id}`]) {
      const r = await call("GET", p);
      check(r.status === 200 && r.data.username === alice.username, `public profile at ${p}`, r);
      check(!("token" in r.data) && !("token_hash" in r.data) && !("password_hash" in r.data), "no secrets", r.data);
    }
  }],
  ["PATCH without a token -> 401", async () => {
    const r = await call("PATCH", `/users/${alice.id}`, { body: { avatar_url: "/avatars/3.png" } });
    check(r.status === 401, "401", r);
  }],
  ["PATCH with a wrong token -> 401", async () => {
    const r = await call("PATCH", `/users/${alice.id}`, { body: { avatar_url: "/avatars/3.png" }, token: "0".repeat(64) });
    check(r.status === 401, "401", r);
  }],
  ["PATCH alice with BOB's token -> 401 (the original hole)", async () => {
    const r = await call("PATCH", `/users/${alice.id}`, { body: { avatar_url: "/avatars/3.png" }, token: bob.token });
    check(r.status === 401, "401", r);
    const after = await call("GET", `/users/${alice.id}`);
    check(after.data.avatar_url === "/avatars/1.png", "alice unchanged", after.data);
  }],
  ["PATCH with the owner's token -> 200 and changed", async () => {
    const r = await call("PATCH", `/users/${alice.id}`, { body: { avatar_url: "/avatars/3.png" }, token: alice.token });
    check(r.status === 200 && r.data.avatar_url === "/avatars/3.png", "avatar updated", r);
    check(!("token_hash" in r.data) && !("password_hash" in r.data), "no token_hash", r.data);
  }],
  ["PATCH with an invalid value (valid token) -> 400", async () => {
    const r = await call("PATCH", `/users/${alice.id}`, { body: { avatar_url: "/evil.png" }, token: alice.token });
    check(r.status === 400, "400", r);
  }],
  ["PATCH unknown id -> 404, garbage id -> 400", async () => {
    const a = await call("PATCH", `/users/999999`, { body: { avatar_url: "/avatars/3.png" }, token: alice.token });
    check(a.status === 404, "404 for unknown id", a);
    const b = await call("PATCH", `/users/abc`, { body: { avatar_url: "/avatars/3.png" }, token: alice.token });
    check(b.status === 400, "400 for garbage id", b);
  }],
  ["malformed JSON and unknown route -> JSON errors, no stack trace", async () => {
    const res = await fetch(BASE + "/users", { method: "POST", headers: json, body: "{bad" });
    const t = await res.text();
    check(res.status === 400 && t.includes("Malformed JSON") && !t.includes("at "), "400 JSON error", [res.status, t.slice(0, 80)]);
    const nf = await call("GET", "/nothing");
    check(nf.status === 404 && nf.data && nf.data.error, "JSON 404", nf);
  }],
  ["login with a password -> 200 profile and a new usable token", async () => {
    const r = await call("POST", "/login", { body: { username: alice.username, password } });
    check(r.status === 200 && r.data.id === alice.id && !("token_hash" in r.data) && !("password_hash" in r.data), "profile", r);
    check(/^[0-9a-f]{64}$/.test(r.data.token) && r.data.token !== alice.token, "new token", r);
    const oldSession = await call("PATCH", `/users/${alice.id}`, { body: { avatar_url: "/avatars/1.png" }, token: alice.token });
    check(oldSession.status === 401, "old token revoked", oldSession);
    alice = r.data;
    const newSession = await call("PATCH", `/users/${alice.id}`, { body: { avatar_url: "/avatars/1.png" }, token: alice.token });
    check(newSession.status === 200, "new token works", newSession);
  }],
  ["login is case-insensitive on the username", async () => {
    const r = await call("POST", "/login", { body: { username: alice.username.toUpperCase(), password } });
    check(r.status === 200, "200", r);
  }],
  ["login: invalid credentials -> same 401", async () => {
    const bads = [
      { username: alice.username, password: "wrong-password" },
      { username: alice.username, password: 123 },
      { username: alice.username, token: bob.token },
      { username: "nobody_here", password },
      { username: alice.username },
      { token: alice.token },
    ];
    const msgs = new Set();
    for (const b of bads) {
      const r = await call("POST", "/login", { body: b });
      check(r.status === 401, `401 for ${JSON.stringify(b).slice(0, 40)}`, r);
      msgs.add(r.data.error);
    }
    check(msgs.size === 1, "one identical error message for all failures", [...msgs]);
  }],
  ["duplicate username (any case) -> 409", async () => {
    const r = await call("POST", "/users", { body: { username: alice.username.toUpperCase(), password, avatar_url: "/avatars/1.png" } });
    check(r.status === 409, "409", r);
  }],
  ["POST with no body -> 400, not a 500 crash", async () => {
    const r = await call("POST", "/users", {});
    check(r.status === 400, "400", r);
    const l = await call("POST", "/login", {});
    check(l.status === 401, "401 for empty login", l);
  }],
];

(async () => {
  let failed = 0;
  for (const [name, fn] of tests) {
    try { await fn(); console.log("PASS", name); }
    catch (e) { failed++; console.log("FAIL", name, "\n     ->", e.message); }
  }
  console.log(failed === 0 ? "\nAll API tests passed." : `\n${failed} test(s) failed.`);
  process.exit(failed ? 1 : 0);
})();
