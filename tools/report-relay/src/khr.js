// Pure KHR1 logic: no Worker or network API, runs under `node --test`.

export const MAX_BODY = 128 * 1024;
export const MAX_LOGS = 5;
const ID_ALPHABET = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";

// key -> [cap (0 = no cap), pattern or null]
const KEYS = {
  kind: [0, /^(error|manual)$/],
  hub: [32, /^\d+\.\d+\.\d+$/],
  hub_hash: [64, null],
  code: [10, /^0x[0-9A-F]{8}$/],
  code_name: [64, /^[A-Za-z0-9_]+$/],
  module: [64, null],
  site: [96, null],
  message: [600, null],
  fw: [32, null],
  ams: [32, null],
  kefir: [32, null],
  model: [48, null],
  mode: [0, /^(app|applet)$/],
  emummc: [0, /^[01]$/],
  lang: [16, null],
  note: [600, null],
};

/** Parse a KHR1 request body. Returns {ok, report:{h, log}} or {ok:false, error}. */
export function parseReport(text) {
  const lines = text.split("\n");
  if (lines[0] !== "KHR1") return bad("first line");
  const h = {};
  let i = 1;
  for (; i < lines.length && lines[i] !== ""; i++) {
    const at = lines[i].indexOf(": ");
    if (at < 1) return bad("header line");
    const key = lines[i].slice(0, at);
    const val = lines[i].slice(at + 2);
    if (!Object.hasOwn(KEYS, key)) return bad("unknown key");
    if (Object.hasOwn(h, key)) return bad("repeated key");
    const [cap, re] = KEYS[key];
    if (cap && val.length > cap) return bad("value too long");
    if (re && !re.test(val)) return bad("value format");
    h[key] = val;
  }
  const log = lines.slice(i + 1).join("\n");
  if (!h.kind || !h.hub) return bad("missing key");
  if (h.kind === "error" && !h.code) return bad("missing code");
  return { ok: true, report: { h, log } };
}
const bad = (error) => ({ ok: false, error });

export const siteFile = (site) => (site || "").replace(/:\d+$/, "");

/** First 12 hex chars of SHA-256 of `<code>|<site file>`. */
export async function fingerprint(h) {
  const data = new TextEncoder().encode(`${h.code}|${siteFile(h.site)}`);
  const d = new Uint8Array(await crypto.subtle.digest("SHA-256", data));
  return Array.from(d.slice(0, 6), (b) => b.toString(16).padStart(2, "0")).join("");
}

export function newId(fill = (a) => crypto.getRandomValues(a)) {
  const b = fill(new Uint8Array(5));
  return "KH-" + Array.from(b, (x) => ID_ALPHABET[x & 31]).join("");
}

const verParts = (v) => (/^\d+\.\d+\.\d+$/.test(v) ? v.split(".").map(Number) : null);
export const validVersion = (v) => verParts(v) !== null;

/** -1, 0, 1. Both arguments must be valid versions. */
export function compareVersions(a, b) {
  const x = verParts(a), y = verParts(b);
  for (let i = 0; i < 3; i++) if (x[i] !== y[i]) return x[i] < y[i] ? -1 : 1;
  return 0;
}

// ---- state comment: <!-- khr count=37 logs=3 versions=0.14.733,0.14.734 -->

const STATE_RE = /<!-- khr count=(\d+) logs=(\d+) versions=([0-9.,]*) ids=([0-9A-Z,-]*) -->/g;
const ID_RE = /^KH-[0-9A-Z]{5}$/;
const lastState = (body) => [...(body || "").matchAll(STATE_RE)].pop();

export const emptyState = () => ({ count: 0, logs: 0, versions: [], ids: [] });

export function renderState(s) {
  return `<!-- khr count=${s.count} logs=${s.logs} versions=${s.versions.join(",")} ids=${s.ids.join(",")} -->`;
}

/** Reads the LAST state comment (our text is always after anything a report can inject). */
export function parseState(body) {
  const m = lastState(body);
  if (!m) return emptyState();
  return {
    count: +m[1], logs: +m[2],
    versions: m[3] ? m[3].split(",").filter(validVersion) : [],
    ids: m[4] ? m[4].split(",").filter((i) => ID_RE.test(i)) : [],
  };
}

/** State after one more report `id` from `hub`; `logAdded` says a log was uploaded. */
export function bumpState(s, hub, logAdded, id) {
  const versions = s.versions.includes(hub) ? s.versions : [...s.versions, hub].slice(-40);
  return { count: s.count + 1, logs: s.logs + (logAdded ? 1 : 0), versions, ids: [...s.ids, id].slice(-30) };
}

const summary = (s) => `**Reports:** ${s.count} · **Hub versions:** ${s.versions.join(", ")}`;

/**
 * Edit an existing body: new summary line (only if it is ours), log link line and new state comment.
 * Text before and after the old comment is kept. No comment: a new one is appended.
 */
export function updateBody(body, s, logLine) {
  const m = lastState(body);
  let before = m ? body.slice(0, m.index) : body;
  const after = m ? body.slice(m.index + m[0].length) : "";
  if (before.startsWith("**Reports:**")) {
    const nl = before.indexOf("\n");
    before = summary(s) + (nl < 0 ? "" : before.slice(nl));
  }
  if (before && !before.endsWith("\n")) before += "\n";
  return before + (logLine ? logLine + "\n" : "") + renderState(s) + after;
}

/** Cut to n UTF-16 units without leaving half a surrogate pair. */
export function cut(s, n) {
  const t = s.slice(0, n);
  return /[\uD800-\uDBFF]$/.test(t) && s.length > n ? t.slice(0, -1) : t;
}

/** Rate-limit key: an IPv6 client counts by its /64 prefix. */
export function rateKey(ip) {
  if (!ip.includes(":") || ip.includes(".")) return ip;
  const [a, b = ""] = ip.split("::");
  const head = a ? a.split(":") : [];
  const rest = b ? b.split(":") : [];
  const groups = ip.includes("::") ? [...head, ...Array(Math.max(0, 8 - head.length - rest.length)).fill("0"), ...rest] : head;
  return groups.slice(0, 4).map((g) => g.toLowerCase().replace(/^0+(?=.)/, "")).join(":") + "::/64";
}

// ---- rendering (all user text is untrusted)

/** For table cells and titles: letters, digits and a few safe marks only (no links, mentions, HTML). */
export function cell(v) {
  return String(v ?? "")
    .replace(/www\./gi, "www_")
    .replace(/[^\p{L}\p{N} ._:()+=-]/gu, "_");
}

export function fence(text) {
  const t = text.replace(/<!--/g, "<! --");
  const longest = Math.max(0, ...(t.match(/`+/g) || []).map((r) => r.length));
  const f = "`".repeat(Math.max(3, longest + 1));
  return `${f}\n${t}\n${f}`;
}

const clean = (s) => s.replace(/\r/g, "").replace(/[\x00-\x08\x0B-\x1F\x7F]/g, "");

/** Last `n` lines of the errors.txt section (whole log when there is no such section). */
export function tail(log, n = 60) {
  let lines = log.split("\n");
  const start = lines.findIndex((l) => l === "==== errors.txt ====");
  if (start >= 0) {
    const rest = lines.slice(start + 1);
    const end = rest.findIndex((l) => /^==== .+ ====$/.test(l));
    lines = end < 0 ? rest : rest.slice(0, end);
  }
  while (lines.length && lines[lines.length - 1].trim() === "") lines.pop();
  const out = lines.slice(-n).map((l) => cut(clean(l), 500)).join("\n");
  return out || "(empty)";
}

export function renderTitle(h, id) {
  if (h.kind === "manual") {
    const note = cell(cut((h.note || "").split("\n")[0], 60));
    return `Manual report ${id}${note ? ": " + note : ""}`;
  }
  return `${cell(h.code_name || h.code)} at ${cell(siteFile(h.site)) || "unknown site"} (${h.hub})`;
}

const TABLE_KEYS = ["kind", "hub", "hub_hash", "code", "code_name", "module", "site", "fw", "ams", "kefir", "model", "mode", "emummc", "lang"];

export function renderBody(report, id, state, logLine) {
  const { h, log } = report;
  const rows = [`| id | ${id} |`, ...TABLE_KEYS.filter((k) => h[k] !== undefined).map((k) => `| ${k} | ${cell(h[k])} |`)];
  const parts = [summary(state), "", "| key | value |\n|---|---|\n" + rows.join("\n")];
  if (h.message) parts.push("**message**\n" + fence(clean(h.message)));
  if (h.note) parts.push("**note**\n" + fence(clean(h.note)));
  parts.push("**errors.txt (last 60 lines)**\n" + fence(tail(log)));
  parts.push("**Logs**\n" + (logLine ? logLine + "\n" : ""));
  return parts.join("\n\n").replace(/\n\n$/, "\n") + renderState(state);
}

export const logLink = (repo, path, id) => `- [${id}](https://github.com/${repo}/blob/HEAD/${path})`;
export const logPath = (id, date = new Date()) => `logs/${date.toISOString().slice(0, 7)}/${id}.txt`;
