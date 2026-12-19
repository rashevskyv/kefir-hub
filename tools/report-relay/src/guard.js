// Isolate-memory guards against GitHub's secondary limits.
// ponytail: per isolate, not global: each Worker instance counts alone, so the real ceiling is
// (instances x 20 new issues/hour). A Durable Object counter would make it global.

const HOUR = 3600_000;
const MAX_NEW_PER_HOUR = 20;
let blockedUntil = 0;
let newIssues = [];

export const guard = {
  /** GitHub said 403/429: stay away until `until` (ms). */
  block(until) { blockedUntil = until; },
  blocked(now = Date.now()) { return now < blockedUntil; },
  allowNewIssue(now = Date.now()) {
    newIssues = newIssues.filter((t) => now - t < HOUR);
    if (newIssues.length >= MAX_NEW_PER_HOUR) return false;
    newIssues.push(now);
    return true;
  },
  reset() { blockedUntil = 0; newIssues = []; },
};
