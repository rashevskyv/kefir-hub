// GitHub App auth + the few REST calls the relay needs. The token never leaves this module.

import { guard } from "./guard.js";

const API = "https://api.github.com";
const tokens = new Map(); // installation id -> {token, exp(ms)}
const keys = new Map(); // pem -> CryptoKey

const b64url = (bytes) =>
  btoa(String.fromCharCode(...new Uint8Array(bytes))).replaceAll("+", "-").replaceAll("/", "_").replace(/=+$/, "");
const enc = (o) => b64url(new TextEncoder().encode(JSON.stringify(o)));

export function toBase64(bytes) {
  let s = "";
  for (let i = 0; i < bytes.length; i += 0x8000) s += String.fromCharCode(...bytes.subarray(i, i + 0x8000));
  return btoa(s);
}

// DER length bytes
const len = (n) => (n < 128 ? [n] : n < 256 ? [0x81, n] : [0x82, n >> 8, n & 255]);

/** WebCrypto imports only PKCS#8. GitHub gives PKCS#1 ("BEGIN RSA PRIVATE KEY"): wrap it. */
export function pemToPkcs8(pem) {
  const der = Uint8Array.from(atob(pem.replace(/-----[^-]+-----|\s/g, "")), (c) => c.charCodeAt(0));
  if (!pem.includes("BEGIN RSA PRIVATE KEY")) return der;
  const algo = [0x30, 0x0d, 0x06, 0x09, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x01, 0x05, 0x00];
  const octet = [0x04, ...len(der.length)];
  const inner = [0x02, 0x01, 0x00, ...algo, ...octet];
  return Uint8Array.from([0x30, ...len(inner.length + der.length), ...inner, ...der]);
}

async function signingKey(pem) {
  if (!keys.has(pem)) {
    keys.set(pem, await crypto.subtle.importKey("pkcs8", pemToPkcs8(pem), { name: "RSASSA-PKCS1-v1_5", hash: "SHA-256" }, false, ["sign"]));
  }
  return keys.get(pem);
}

export async function appJwt(appId, pem, now = Date.now()) {
  const iat = Math.floor(now / 1000) - 60;
  const head = `${enc({ alg: "RS256", typ: "JWT" })}.${enc({ iat, exp: iat + 600, iss: appId })}`;
  const sig = await crypto.subtle.sign("RSASSA-PKCS1-v1_5", await signingKey(pem), new TextEncoder().encode(head));
  return `${head}.${b64url(sig)}`;
}

/** The message holds only method, path (no query) and status: safe to log. */
export class GitHubError extends Error {
  constructor(message, status = 0) { super(message); this.status = status; }
}

export function makeGithub(env, fetchFn = fetch) {
  const repo = env.GITHUB_REPO;

  async function raw(method, path, token, body) {
    if (guard.blocked()) throw new GitHubError("blocked by earlier 403/429");
    const res = await fetchFn(API + path, {
      method,
      signal: AbortSignal.timeout(10_000),
      headers: {
        Authorization: `Bearer ${token}`,
        Accept: "application/vnd.github+json",
        "X-GitHub-Api-Version": "2022-11-28",
        "User-Agent": "kefir-hub-report-relay",
        ...(body ? { "Content-Type": "application/json" } : {}),
      },
      body: body ? JSON.stringify(body) : undefined,
    });
    if (!res.ok) {
      if (res.status === 403 || res.status === 429) {
        const wait = Number(res.headers.get("retry-after"));
        guard.block(Date.now() + (wait > 0 ? Math.min(wait, 3600) : 60) * 1000);
      }
      throw new GitHubError(`${method} ${path.split("?")[0]} -> ${res.status}`, res.status); // no GitHub text kept
    }
    return res.status === 204 ? null : res.json();
  }

  async function token() {
    const id = env.GITHUB_INSTALLATION_ID;
    const hit = tokens.get(id);
    if (hit && hit.exp > Date.now()) return hit.token;
    const jwt = await appJwt(env.GITHUB_APP_ID, env.GITHUB_APP_PRIVATE_KEY);
    const r = await raw("POST", `/app/installations/${id}/access_tokens`, jwt);
    tokens.set(id, { token: r.token, exp: Date.parse(r.expires_at) - 5 * 60_000 });
    return r.token;
  }

  // A 401 means the cached token died early: drop it and retry the call once.
  async function call(method, path, body) {
    try {
      return await raw(method, path, await token(), body);
    } catch (e) {
      if (!(e instanceof GitHubError) || e.status !== 401) throw e;
      tokens.delete(env.GITHUB_INSTALLATION_ID);
      return raw(method, path, await token(), body);
    }
  }

  return {
    /** Newest issue (any state, pull requests skipped) with this label, or null. */
    async findIssue(label) {
      const r = await call("GET", `/repos/${repo}/issues?labels=${encodeURIComponent(label)}&state=all&per_page=10`);
      return r.find((i) => !i.pull_request) || null;
    },
    createIssue: (title, body, labels) => call("POST", `/repos/${repo}/issues`, { title, body, labels }),
    patchIssue: (n, fields) => call("PATCH", `/repos/${repo}/issues/${n}`, fields),
    comment: (n, body) => call("POST", `/repos/${repo}/issues/${n}/comments`, { body }),
    uploadLog: (path, text, id) =>
      call("PUT", `/repos/${repo}/contents/${path}`, { message: `log ${id}`, content: toBase64(new TextEncoder().encode(text)) }),
  };
}
