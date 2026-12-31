import { test, beforeEach } from "node:test";
import assert from "node:assert/strict";
import { generateKeyPairSync, createPublicKey, verify } from "node:crypto";
import { handle } from "../src/index.js";
import { appJwt } from "../src/github.js";
import { guard } from "../src/guard.js";
import { renderState, parseState } from "../src/khr.js";

beforeEach(() => guard.reset());

const { privateKey, publicKey } = generateKeyPairSync("rsa", {
  modulusLength: 2048,
  privateKeyEncoding: { type: "pkcs1", format: "pem" }, // what GitHub gives
  publicKeyEncoding: { type: "spki", format: "pem" },
});
let n = 0;
const env = () => ({
  GITHUB_REPO: "o/r", GITHUB_APP_ID: "123", GITHUB_INSTALLATION_ID: String(++n), GITHUB_APP_PRIVATE_KEY: privateKey,
});

/**
 * Fake GitHub. `issues` is what the label search returns. `override(method, path, calls)` may return a
 * Response (or undefined to use the default answer).
 */
function fakeGithub(issues, override = () => undefined) {
  const calls = [];
  const fetchFn = async (url, init = {}) => {
    const u = new URL(url);
    const body = init.body ? JSON.parse(init.body) : undefined;
    calls.push({ method: init.method, path: u.pathname, query: u.search, body, auth: init.headers.Authorization });
    const json = (o, status = 200) => new Response(JSON.stringify(o), { status });
    const o = override(init.method, u.pathname, calls);
    if (o) return o;
    if (u.pathname.endsWith("/access_tokens")) return json({ token: "ghs_TOKEN", expires_at: new Date(Date.now() + 3600e3).toISOString() }, 201);
    if (init.method === "GET") return json(issues ? [].concat(issues) : []);
    return json({ number: 7 }, 201);
  };
  const writes = () => calls.filter((c) => c.method !== "GET" && !c.path.endsWith("/access_tokens"));
  return { fetchFn, calls, writes };
}

const req = (body, extra = {}) =>
  new Request("https://report.customfw.xyz/v1/report", { method: "POST", body, headers: { "CF-Connecting-IP": "1.2.3.4" }, ...extra });
const report = (hub = "0.14.733", log = "==== errors.txt ====\nline1") =>
  `KHR1\nkind: error\nhub: ${hub}\ncode: 0x0000AB12\ncode_name: Err_X\nsite: a.cpp:5\nmessage: boom\n\n${log}`;
const lines = (r) => r.text().then((t) => Object.fromEntries(t.trim().split("\n").map((l) => l.split(": "))));
const st = (o = {}) => ({ count: 3, logs: 1, versions: ["0.14.733"], ids: ["KH-OLD01"], ...o });
const issue = (over) => ({ number: 7, state: "open", labels: [], body: "x\n" + renderState(st()), ...over });
const closed = (...labels) => issue({ state: "closed", labels: labels.map((name) => ({ name })) });
const putFails = (status) => (m) => (m === "PUT" ? new Response("secret ghs_TOKEN body", { status }) : undefined);

test("no issue: log upload, issue created with labels, status new, ID in state", async () => {
  const gh = fakeGithub(null);
  const res = await handle(req(report()), env(), gh.fetchFn, new Date("2026-12-19T00:00:00Z"));
  assert.equal(res.status, 200);
  const out = await lines(res);
  assert.equal(out.status, "new");
  assert.match(out.id, /^KH-[0-9A-Z]{5}$/);
  const w = gh.writes();
  assert.deepEqual(w.map((c) => c.method + " " + c.path.replace(out.id, "ID")), ["PUT /repos/o/r/contents/logs/2026-12/ID.txt", "POST /repos/o/r/issues"]);
  const created = w[1].body;
  assert.equal(created.labels[0], "auto-report");
  assert.match(created.labels[1], /^fp:[0-9a-f]{12}$/);
  assert.deepEqual(parseState(created.body), { count: 1, logs: 1, versions: ["0.14.733"], ids: [out.id] });
  assert.match(gh.calls[1].query, /labels=fp%3A[0-9a-f]{12}&state=all/);
  assert.ok(gh.calls.every((c) => c.path.endsWith("access_tokens") || c.auth === "Bearer ghs_TOKEN"));
  assert.ok(!gh.calls.some((c) => c.path.endsWith("/labels")), "labels are not created by hand");
  assert.equal(Buffer.from(w[0].body.content, "base64").toString(), "==== errors.txt ====\nline1");
});

test("open issue: one PATCH with new counter and ID, owner text kept", async () => {
  const body = "owner first line\n" + renderState(st()) + "\nowner tail";
  const gh = fakeGithub(issue({ body }));
  const out = await lines(await handle(req(report("0.14.734")), env(), gh.fetchFn));
  assert.equal(out.status, "known");
  const w = gh.writes();
  assert.deepEqual(w.map((c) => c.method), ["PUT", "PATCH"]);
  assert.deepEqual(parseState(w[1].body.body), { count: 4, logs: 2, versions: ["0.14.733", "0.14.734"], ids: ["KH-OLD01", out.id] });
  assert.ok(w[1].body.body.startsWith("owner first line\n"));
  assert.ok(w[1].body.body.endsWith("\nowner tail"));
  assert.equal(w[1].body.state, undefined);
});

test("open issue whose body lost the state comment: nothing of the body is lost", async () => {
  const gh = fakeGithub(issue({ body: "owner wrote this\nsecond" }));
  const out = await lines(await handle(req(report()), env(), gh.fetchFn));
  const b = gh.writes()[1].body.body;
  assert.ok(b.startsWith("owner wrote this\nsecond\n- ["));
  assert.deepEqual(parseState(b), { count: 1, logs: 1, versions: ["0.14.733"], ids: [out.id] });
});

test("open issue with 5 logs: no upload", async () => {
  const gh = fakeGithub(issue({ body: renderState(st({ logs: 5 })) }));
  await handle(req(report()), env(), gh.fetchFn);
  assert.deepEqual(gh.writes().map((c) => c.method), ["PATCH"]);
});

test("open issue with 5 logs: the first report of a new Hub version keeps its log", async () => {
  const gh = fakeGithub(issue({ body: renderState(st({ logs: 5 })) }));
  await handle(req(report("0.14.900")), env(), gh.fetchFn);
  assert.deepEqual(gh.writes().map((c) => c.method), ["PUT", "PATCH"]);
});

test("closed with fixed-in, older Hub: nothing written, fixed", async () => {
  const gh = fakeGithub(closed("fixed-in:0.14.740"));
  const out = await lines(await handle(req(report("0.14.733")), env(), gh.fetchFn));
  assert.equal(out.status, "fixed");
  assert.equal(out.fixed_in, "0.14.740");
  assert.equal(gh.writes().length, 0);
});

test("several fixed-in labels: the highest counts", async () => {
  const gh = fakeGithub(closed("fixed-in:0.14.740", "fixed-in:0.14.9", "fixed-in:0.15.1"));
  const out = await lines(await handle(req(report("0.15.0")), env(), gh.fetchFn));
  assert.equal(out.status, "fixed");
  assert.equal(out.fixed_in, "0.15.1");
});

test("closed with fixed-in, same or newer Hub: comment first, then reopen", async () => {
  for (const hub of ["0.14.740", "0.15.0"]) {
    const gh = fakeGithub(closed("fixed-in:0.14.740"));
    const out = await lines(await handle(req(report(hub)), env(), gh.fetchFn));
    assert.equal(out.status, "known");
    const w = gh.writes();
    assert.deepEqual(w.map((c) => c.method), ["PUT", "POST", "PATCH"]);
    assert.match(w[1].path, /\/issues\/7\/comments$/);
    assert.ok(w[1].body.body.includes(hub) && w[1].body.body.includes(out.id));
    assert.equal(w[2].body.state, "open");
    assert.deepEqual(parseState(w[2].body.body).ids, ["KH-OLD01", out.id]);
  }
});

test("reopen uploads its log even with 5 logs; a failed comment does not stop the reopen", async () => {
  const issueFull = closed("fixed-in:0.14.740");
  issueFull.body = renderState(st({ logs: 5 }));
  const gh = fakeGithub(issueFull, (m, p) => (m === "POST" && p.endsWith("/comments") ? new Response("no", { status: 500 }) : undefined));
  const res = await handle(req(report("0.14.741")), env(), gh.fetchFn);
  assert.equal(res.status, 200);
  assert.deepEqual(gh.writes().map((c) => c.method), ["PUT", "POST", "PATCH"]);
  assert.equal(gh.writes()[2].body.state, "open");
});

test("closed without fixed-in: nothing written, known", async () => {
  const gh = fakeGithub(closed("wontfix", "fixed-in:junk"));
  const out = await lines(await handle(req(report()), env(), gh.fetchFn));
  assert.equal(out.status, "known");
  assert.equal(gh.writes().length, 0);
});

test("pull requests in the issue list are skipped", async () => {
  const gh = fakeGithub([issue({ number: 3, pull_request: {} }), issue({ number: 9 })]);
  await handle(req(report()), env(), gh.fetchFn);
  assert.match(gh.writes().at(-1).path, /\/issues\/9$/);
  const only = fakeGithub([issue({ number: 3, pull_request: {} })]);
  assert.equal((await lines(await handle(req(report()), env(), only.fetchFn))).status, "new");
});

test("manual: never searched, always a new issue with label manual", async () => {
  const gh = fakeGithub(issue());
  const out = await lines(await handle(req("KHR1\nkind: manual\nhub: 0.14.733\nnote: it hangs\n\n==== log.txt ====\nx"), env(), gh.fetchFn));
  assert.equal(out.status, "new");
  assert.ok(!gh.calls.some((c) => c.method === "GET"));
  const created = gh.writes().find((c) => c.path === "/repos/o/r/issues").body;
  assert.deepEqual(created.labels, ["manual"]);
  assert.match(created.title, /^Manual report KH-[0-9A-Z]{5}: it hangs$/);
});

test("log upload 409/422: retried with a new ID, the answer carries the ID finally used", async () => {
  let puts = 0;
  const gh = fakeGithub(null, (m) => (m === "PUT" && ++puts <= 2 ? new Response("exists", { status: puts === 1 ? 409 : 422 }) : undefined));
  const res = await handle(req(report()), env(), gh.fetchFn);
  const out = await lines(res);
  assert.equal(res.status, 200);
  const putCalls = gh.writes().filter((c) => c.method === "PUT");
  assert.equal(putCalls.length, 3);
  assert.equal(new Set(putCalls.map((c) => c.path)).size, 3);
  assert.ok(putCalls[2].path.includes(out.id));
  const created = gh.writes().at(-1).body;
  assert.ok(created.body.includes(`/${out.id}.txt`));
  assert.deepEqual(parseState(created.body).ids, [out.id]);
});

test("log upload keeps failing (409 x3, or 500): issue filed without log link, 200", async () => {
  for (const status of [409, 500]) {
    const gh = fakeGithub(null, putFails(status));
    const res = await handle(req(report()), env(), gh.fetchFn);
    assert.equal(res.status, 200, String(status));
    assert.equal(gh.writes().filter((c) => c.method === "PUT").length, status === 409 ? 3 : 1);
    const created = gh.writes().at(-1).body;
    assert.ok(!created.body.includes("github.com"));
    assert.equal(parseState(created.body).logs, 0);
  }
});

test("a log of only whitespace is not uploaded", async () => {
  const gh = fakeGithub(null);
  await handle(req(report("0.14.733", " \n\t\n  ")), env(), gh.fetchFn);
  assert.deepEqual(gh.writes().map((c) => c.method), ["POST"]);
});

test("http edge cases", async () => {
  const gh = fakeGithub(null);
  const e = env();
  assert.equal((await handle(new Request("https://x/other", { method: "POST" }), e, gh.fetchFn)).status, 404);
  assert.equal((await handle(new Request("https://x/v1/report"), e, gh.fetchFn)).status, 405);
  assert.equal((await handle(req("nope"), e, gh.fetchFn)).status, 400);
  const big = "KHR1\nkind: manual\nhub: 1.2.3\n\n" + "a".repeat(128 * 1024);
  assert.equal((await handle(req(big), e, gh.fetchFn)).status, 413);
  const fits = "KHR1\nkind: manual\nhub: 1.2.3\n\n" + "a".repeat(128 * 1024 - 31);
  assert.equal((await handle(req(fits), e, gh.fetchFn)).status, 200);
  assert.equal((await handle(req("x", { headers: { "Content-Length": String(200 * 1024) } }), e, gh.fetchFn)).status, 413);
  const before = gh.calls.length;
  assert.equal((await handle(req(report(), { headers: { Origin: "https://evil.example" } }), e, gh.fetchFn)).status, 403);
  assert.equal(gh.calls.length, before);
});

test("rate limit: key is the IP, IPv6 is cut to /64", async () => {
  const gh = fakeGithub(null);
  const keys = [];
  const e = { ...env(), RATE_LIMITER: { limit: async ({ key }) => (keys.push(key), { success: key !== "1.2.3.4" }) } };
  assert.equal((await handle(req(report()), e, gh.fetchFn)).status, 429);
  assert.equal(gh.calls.length, 0);
  const v6 = (ip) => req(report(), { headers: { "CF-Connecting-IP": ip } });
  await handle(v6("2001:db8:1:2::1"), e, gh.fetchFn);
  await handle(v6("2001:db8:1:2:ffff::9"), e, gh.fetchFn);
  assert.equal(keys[1], keys[2]);
});

test("GitHub failure gives 502, logs only method/path/status, leaks nothing", async () => {
  const logged = [];
  const orig = console.error;
  console.error = (...a) => logged.push(a.join(" "));
  try {
    const fetchFn = async (url) =>
      url.endsWith("/access_tokens")
        ? new Response(JSON.stringify({ token: "ghs_SECRET", expires_at: new Date(Date.now() + 3600e3).toISOString() }))
        : new Response("server said ghs_SECRET and the body", { status: 500 });
    const res = await handle(req(report("0.14.733", "log text SECRETLOG")), env(), fetchFn);
    assert.equal(res.status, 502);
    assert.ok(!(await res.text()).includes("ghs_SECRET"));
  } finally {
    console.error = orig;
  }
  assert.ok(logged.length > 0, "the failure is logged");
  assert.ok(logged.every((l) => /^(GET|POST|PUT|PATCH) \/[\w/.:-]* -> \d{3}$/.test(l)), logged.join("|"));
  assert.ok(!logged.join("").match(/ghs_SECRET|SECRETLOG|boom/));
});

test("403 from GitHub: later requests get 502 at once without calling GitHub, until retry-after passes", async () => {
  const gh = fakeGithub(null, (m, p) => (p.includes("/issues") && m === "GET" ? new Response("abuse", { status: 403, headers: { "retry-after": "30" } }) : undefined));
  const e = env();
  assert.equal((await handle(req(report()), e, gh.fetchFn)).status, 502);
  const before = gh.calls.length;
  assert.equal((await handle(req(report()), e, gh.fetchFn)).status, 502);
  assert.equal(gh.calls.length, before);
  assert.ok(guard.blocked(Date.now() + 29_000));
  assert.ok(!guard.blocked(Date.now() + 31_000));
});

test("429 without retry-after blocks for 60 s", async () => {
  const gh = fakeGithub(null, (m) => (m === "GET" ? new Response("slow", { status: 429 }) : undefined));
  await handle(req(report()), env(), gh.fetchFn);
  assert.ok(guard.blocked(Date.now() + 59_000));
  assert.ok(!guard.blocked(Date.now() + 61_000));
});

test("at most 20 new issues per hour per isolate, then 429", async () => {
  const gh = fakeGithub(null);
  const e = env();
  for (let i = 0; i < 20; i++) assert.equal((await handle(req(report()), e, gh.fetchFn)).status, 200);
  assert.equal((await handle(req(report()), e, gh.fetchFn)).status, 429);
  assert.equal(gh.calls.filter((c) => c.path === "/repos/o/r/issues" && c.method === "POST").length, 20);
  assert.ok(guard.allowNewIssue(Date.now() + 3600_001));
});

test("401 drops the cached token and retries the call once", async () => {
  let tokens = 0, first = true;
  const gh = fakeGithub(null, (m, p) => {
    if (p.endsWith("/access_tokens")) { tokens++; return undefined; }
    if (m === "GET" && first) { first = false; return new Response("bad credentials", { status: 401 }); }
  });
  const e = env();
  const res = await handle(req(report()), e, gh.fetchFn);
  assert.equal(res.status, 200);
  assert.equal(tokens, 2);
  assert.equal(gh.calls.filter((c) => c.method === "GET").length, 2);
});

test("JWT from a PKCS#1 key verifies with the public key", async () => {
  const jwt = await appJwt("123", privateKey, 1_800_000_000_000);
  const [h, p, s] = jwt.split(".");
  const claims = JSON.parse(Buffer.from(p, "base64url"));
  assert.equal(claims.iss, "123");
  assert.ok(claims.exp - claims.iat <= 600);
  assert.ok(verify("sha256", Buffer.from(`${h}.${p}`), createPublicKey(publicKey), Buffer.from(s, "base64url")));
});
