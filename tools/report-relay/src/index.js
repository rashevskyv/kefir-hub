import { makeGithub, GitHubError } from "./github.js";
import { guard } from "./guard.js";
import {
  MAX_BODY, MAX_LOGS, parseReport, fingerprint, newId, validVersion, compareVersions, emptyState,
  parseState, bumpState, updateBody, renderBody, renderTitle, logLink, logPath, rateKey,
} from "./khr.js";

const text = (status, body) =>
  new Response(body, { status, headers: { "Content-Type": "text/plain; charset=utf-8" } });

class Limited extends Error {}

/** Read the body, stopping as soon as it passes the cap. Returns null when too large. */
async function readCapped(request) {
  if (!request.body) return "";
  const reader = request.body.getReader();
  const chunks = [];
  let size = 0;
  for (;;) {
    const { done, value } = await reader.read();
    if (done) break;
    size += value.length;
    if (size > MAX_BODY) { await reader.cancel(); return null; }
    chunks.push(value);
  }
  const all = new Uint8Array(size);
  let at = 0;
  for (const c of chunks) { all.set(c, at); at += c.length; }
  return new TextDecoder("utf-8").decode(all); // invalid bytes become U+FFFD
}

// Only GitHubError messages (method, path, status) are safe to log; anything else logs its name.
const logFailure = (e) => console.error(e instanceof GitHubError ? e.message : `relay error: ${e?.name}`);

/**
 * Upload the log; on 409/422 (path taken) retry twice with a new ID. `ctx.id` ends as the ID used.
 * A failed upload is not fatal: returns "" and the issue is filed without a log link.
 */
async function upload(ctx, log, gh, repo, now) {
  if (!log.trim()) return "";
  for (let attempt = 0; ; attempt++) {
    const path = logPath(ctx.id, now);
    try {
      await gh.uploadLog(path, log, ctx.id);
      return logLink(repo, path, ctx.id);
    } catch (e) {
      if (e instanceof GitHubError && (e.status === 409 || e.status === 422) && attempt < 2) { ctx.id = newId(); continue; }
      logFailure(e);
      return "";
    }
  }
}

const fixedVersion = (issue) =>
  issue.labels.map((l) => l.name).filter((n) => n.startsWith("fixed-in:") && validVersion(n.slice(9)))
    .map((n) => n.slice(9)).sort(compareVersions).pop();

/** File one report. Returns {status, fixed_in?}. Throws on GitHub failure. */
async function file(report, ctx, env, gh, now) {
  const { h, log } = report;
  const repo = env.GITHUB_REPO;

  const create = async (labels) => {
    if (!guard.allowNewIssue()) throw new Limited();
    const line = await upload(ctx, log, gh, repo, now);
    const state = bumpState(emptyState(), h.hub, !!line, ctx.id);
    await gh.createIssue(renderTitle(h, ctx.id), renderBody(report, ctx.id, state, line), labels);
    return { status: "new" };
  };

  // GitHub creates labels that do not exist when an issue is created with them.
  if (h.kind === "manual") return create(["manual"]);

  const fp = await fingerprint(h);
  const issue = await gh.findIssue(`fp:${fp}`);
  // ponytail: two first reports of one error at the same instant can create two issues; no lock
  if (!issue) return create(["auto-report", `fp:${fp}`]);

  issue.body ||= "";
  const state = parseState(issue.body);
  if (issue.state === "open") {
    // a newer Hub may log what the older ones did not, so its first report keeps the log too
    const wanted = state.logs < MAX_LOGS || !state.versions.includes(h.hub);
    const line = wanted ? await upload(ctx, log, gh, repo, now) : "";
    // ponytail: every report of an open issue is one GitHub write (secondary limit: a few hundred writes/hour)
    await gh.patchIssue(issue.number, { body: updateBody(issue.body, bumpState(state, h.hub, !!line, ctx.id), line) });
    return { status: "known" };
  }

  const fixedIn = fixedVersion(issue);
  if (!fixedIn) return { status: "known" };
  if (compareVersions(h.hub, fixedIn) < 0) return { status: "fixed", fixed_in: fixedIn };

  const line = await upload(ctx, log, gh, repo, now); // a reopen always uploads its log
  // Comment first, so a failed comment cannot leave a reopened issue without its note; it is not fatal.
  try {
    await gh.comment(issue.number, `Reopened: report ${ctx.id} from Hub ${h.hub}, which should have the fix (${fixedIn}).${line ? "\n" + line : ""}`);
  } catch (e) { logFailure(e); }
  await gh.patchIssue(issue.number, { state: "open", body: updateBody(issue.body, bumpState(state, h.hub, !!line, ctx.id), line) });
  return { status: "known" };
}

export async function handle(request, env, fetchFn = fetch, now = new Date()) {
  const url = new URL(request.url);
  if (url.pathname !== "/v1/report") return text(404, "not found\n");
  if (request.method !== "POST") return text(405, "method not allowed\n");
  if (request.headers.has("Origin")) return text(403, "forbidden\n"); // a web page always sends Origin, the Hub never

  if (env.RATE_LIMITER) {
    const key = rateKey(request.headers.get("CF-Connecting-IP") || "unknown");
    if (!(await env.RATE_LIMITER.limit({ key })).success) return text(429, "rate limit\n");
  }
  if (guard.blocked()) return text(502, "upstream error\n"); // GitHub asked us to wait: do not call it

  const declared = Number(request.headers.get("Content-Length"));
  if (declared > MAX_BODY) return text(413, "too large\n");
  const body = await readCapped(request);
  if (body === null) return text(413, "too large\n");

  const parsed = parseReport(body);
  if (!parsed.ok) return text(400, "bad report\n");

  const ctx = { id: newId() };
  try {
    const r = await file(parsed.report, ctx, env, makeGithub(env, fetchFn), now);
    return text(200, `id: ${ctx.id}\nstatus: ${r.status}\n${r.fixed_in ? `fixed_in: ${r.fixed_in}\n` : ""}`);
  } catch (e) {
    if (e instanceof Limited) return text(429, "rate limit\n");
    logFailure(e);
    return text(502, "upstream error\n"); // GitHub text and token never reach the client
  }
}

export default { fetch: (request, env) => handle(request, env) };
