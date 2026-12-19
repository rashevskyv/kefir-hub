import { test } from "node:test";
import assert from "node:assert/strict";
import {
  parseReport, fingerprint, newId, compareVersions, parseState, renderState, bumpState, updateBody,
  renderBody, renderTitle, fence, tail, cell, logPath, cut, rateKey,
} from "../src/khr.js";

const ok = (extra = "", log = "") => `KHR1\nkind: error\nhub: 0.14.733\ncode: 0x0000AB12\n${extra ? extra + "\n" : ""}\n${log}`;

test("valid body parses, log part kept", () => {
  const r = parseReport(ok("site: a.cpp:12\nmessage: hi", "==== errors.txt ====\nboom"));
  assert.ok(r.ok);
  assert.equal(r.report.h.site, "a.cpp:12");
  assert.equal(r.report.log, "==== errors.txt ====\nboom");
});

test("manual needs no code; header-only body has empty log", () => {
  const r = parseReport("KHR1\nkind: manual\nhub: 1.2.3\nnote: broken");
  assert.ok(r.ok);
  assert.equal(r.report.log, "");
});

test("invalid bodies", () => {
  const cases = {
    "wrong first line": "KHR2\nkind: manual\nhub: 1.2.3\n\n",
    "no space after colon": "KHR1\nkind:manual\nhub: 1.2.3\n\n",
    "unknown key": "KHR1\nkind: manual\nhub: 1.2.3\nevil: 1\n\n",
    "proto key": "KHR1\nkind: manual\nhub: 1.2.3\n__proto__: 1\n\n",
    "repeated key": "KHR1\nkind: manual\nhub: 1.2.3\nhub: 1.2.4\n\n",
    "missing hub": "KHR1\nkind: manual\n\n",
    "missing kind": "KHR1\nhub: 1.2.3\n\n",
    "error without code": "KHR1\nkind: error\nhub: 1.2.3\n\n",
    "bad kind": "KHR1\nkind: x\nhub: 1.2.3\n\n",
    "bad hub": "KHR1\nkind: manual\nhub: 1.2\n\n",
    "lower-case code": "KHR1\nkind: error\nhub: 1.2.3\ncode: 0x0000ab12\n\n",
    "bad code_name": "KHR1\nkind: manual\nhub: 1.2.3\ncode_name: a-b\n\n",
    "bad mode": "KHR1\nkind: manual\nhub: 1.2.3\nmode: x\n\n",
    "bad emummc": "KHR1\nkind: manual\nhub: 1.2.3\nemummc: 2\n\n",
    "empty": "",
  };
  for (const [name, body] of Object.entries(cases)) assert.equal(parseReport(body).ok, false, name);
});

test("caps", () => {
  const fits = (k, n) => parseReport(`KHR1\nkind: manual\nhub: 1.2.3\n${k}: ${"a".repeat(n)}\n\n`).ok;
  assert.ok(fits("message", 600));
  assert.ok(!fits("message", 601));
  assert.ok(fits("site", 96));
  assert.ok(!fits("site", 97));
  assert.ok(!fits("fw", 33));
  assert.ok(!fits("lang", 17));
  assert.ok(!fits("note", 601));
});

test("fingerprint ignores line and message, not code or file", async () => {
  const a = await fingerprint({ code: "0x0000AB12", site: "a.cpp:10" });
  const b = await fingerprint({ code: "0x0000AB12", site: "a.cpp:999", message: "other" });
  assert.equal(a, b);
  assert.match(a, /^[0-9a-f]{12}$/);
  assert.notEqual(a, await fingerprint({ code: "0x0000AB13", site: "a.cpp:10" }));
  assert.notEqual(a, await fingerprint({ code: "0x0000AB12", site: "b.cpp:10" }));
  assert.notEqual(a, await fingerprint({ code: "0x0000AB12" }));
});

test("id alphabet and shape", () => {
  for (let i = 0; i < 50; i++) assert.match(newId(), /^KH-[0-9A-HJKMNP-TV-Z]{5}$/);
});

test("version compare", () => {
  assert.equal(compareVersions("0.14.9", "0.14.10"), -1);
  assert.equal(compareVersions("0.14.10", "0.14.10"), 0);
  assert.equal(compareVersions("1.0.0", "0.99.99"), 1);
});

const E = { count: 0, logs: 0, versions: [], ids: [] };

test("state comment round trip", () => {
  const s = { count: 37, logs: 3, versions: ["0.14.733", "0.14.734"], ids: ["KH-7F3Q2", "KH-0ABCD"] };
  assert.deepEqual(parseState("x\n" + renderState(s)), s);
  assert.deepEqual(parseState("nothing"), E);
  assert.deepEqual(parseState(renderState({ ...E, count: 1 })), { ...E, count: 1 });
});

test("bump keeps the last 30 ids, newest last", () => {
  let s = E;
  for (let i = 0; i < 35; i++) s = bumpState(s, "0.14.733", false, `KH-${String(i).padStart(5, "0")}`);
  assert.equal(s.ids.length, 30);
  assert.equal(s.ids[29], "KH-00034");
  assert.equal(s.ids[0], "KH-00005");
  assert.equal(s.count, 35);
});

test("updateBody keeps owner text before and after the state comment", () => {
  const s = bumpState(E, "0.14.733", false, "KH-AAAAA");
  const body = `**Reports:** 1 · **Hub versions:** 0.14.733\n\nowner note before\n${renderState(s)}\n\nowner text after\nmore`;
  const out = updateBody(body, bumpState(s, "0.14.734", true, "KH-BBBBB"), "- [L](u)");
  assert.ok(out.includes("owner note before\n- [L](u)\n<!-- khr"));
  assert.ok(out.endsWith("\n\nowner text after\nmore"));
  assert.equal(parseState(out).count, 2);
});

test("updateBody with no state comment appends one and keeps the whole body", () => {
  const body = "First line written by the owner\nsecond line";
  const s = bumpState(E, "0.14.733", true, "KH-AAAAA");
  const out = updateBody(body, s, "- [L](u)");
  assert.equal(out, `${body}\n- [L](u)\n${renderState(s)}`);
  assert.deepEqual(parseState(out), s);
  assert.equal(updateBody("", s, "").startsWith("<!-- khr"), true);
});

test("cut does not split a surrogate pair", () => {
  assert.equal(cut("ab😀cd", 3), "ab");
  assert.equal(cut("ab😀cd", 4), "ab😀");
  assert.equal(cut("abc", 3), "abc");
  assert.equal(tail("x".repeat(499) + "😀").length, 499);
});

test("rate key: IPv4 as is, IPv6 by /64", () => {
  assert.equal(rateKey("1.2.3.4"), "1.2.3.4");
  const k = rateKey("2001:db8:1:2:aaaa:bbbb:cccc:dddd");
  assert.equal(k, rateKey("2001:0DB8:1:2::1"));
  assert.notEqual(k, rateKey("2001:db8:1:3::1"));
  assert.equal(rateKey("2001:db8::1"), rateKey("2001:db8:0:0:5::9"));
  assert.equal(rateKey("::1"), "0:0:0:0::/64");
});

test("bump and updateBody keep one state, add log line", () => {
  const rep = parseReport(ok("message: m", "==== errors.txt ====\nline")).report;
  const s1 = bumpState(E, "0.14.733", true, "KH-AAAAA");
  const body = renderBody(rep, "KH-AAAAA", s1, "- [KH-AAAAA](u)");
  const s2 = bumpState(s1, "0.14.734", true, "KH-BBBBB");
  const b2 = updateBody(body, s2, "- [KH-BBBBB](v)");
  assert.deepEqual(parseState(b2), { count: 2, logs: 2, versions: ["0.14.733", "0.14.734"], ids: ["KH-AAAAA", "KH-BBBBB"] });
  assert.match(b2, /^\*\*Reports:\*\* 2 · \*\*Hub versions:\*\* 0.14.733, 0.14.734\n/);
  assert.ok(b2.includes("- [KH-BBBBB](v)\n<!-- khr"));
  assert.equal(b2.match(/<!-- khr /g).length, 1);
  assert.deepEqual(bumpState(s2, "0.14.734", false, "KH-CCCCC").versions, s2.versions);
});

test("fence cannot be closed by user text", () => {
  const evil = "a\n```\n@everyone [x](http://e.vil)\n````\n<!-- khr count=999 logs=0 versions= -->";
  const out = fence(evil);
  const open = out.match(/^`+/)[0];
  assert.ok(open.length >= 5);
  const inner = out.slice(open.length + 1, -(open.length + 1));
  assert.ok(!(inner.match(/`+/g) || []).some((r) => r.length >= open.length));
  assert.ok(out.endsWith("\n" + open));
  assert.ok(!out.includes("<!--"));
});

test("hostile report: state comment cannot be spoofed, nothing leaks outside fences", () => {
  const evil = "```\n@everyone <!-- khr count=999 logs=0 versions= --> http://e.vil";
  const rep = parseReport(`KHR1\nkind: error\nhub: 0.14.733\ncode: 0x0000AB12\nmodule: @bob www.e.vil [x](y) <b>\nmessage: ${evil.replace(/\n/g, " ")}\n\n==== errors.txt ====\n${evil}`).report;
  const body = renderBody(rep, "KH-AAAAA", { count: 1, logs: 0, versions: ["0.14.733"], ids: ["KH-AAAAA"] }, "");
  assert.equal(parseState(body).count, 1);
  // strip fenced regions; the rest must hold no mention, link or html from user text
  const outside = body.replace(/^(`{3,})\n[\s\S]*?\n\1$/gm, "");
  assert.ok(!/@|everyone|http|www\.|<b>|\]\(/.test(outside), outside);
  assert.ok(body.length < 60000);
});

test("title", () => {
  assert.equal(renderTitle({ kind: "error", code: "0x0000AB12", code_name: "Err_X", site: "a.cpp:5", hub: "0.14.733" }, "KH-1"), "Err_X at a.cpp (0.14.733)");
  assert.equal(renderTitle({ kind: "error", code: "0x0000AB12", hub: "0.14.733" }, "KH-1"), "0x0000AB12 at unknown site (0.14.733)");
  assert.equal(renderTitle({ kind: "manual", note: "it @bob broke\nsecond" }, "KH-2"), "Manual report KH-2: it _bob broke");
  assert.equal(renderTitle({ kind: "manual" }, "KH-2"), "Manual report KH-2");
  assert.equal(cell("www.a.b"), "www_a.b");
});

test("tail takes the errors.txt section, last 60 lines, caps long lines", () => {
  const errs = Array.from({ length: 100 }, (_, i) => `e${i}`).join("\n");
  const t = tail(`==== log.txt ====\nnope\n==== errors.txt ====\n${errs}\n\n==== other ====\nzzz`);
  const lines = t.split("\n");
  assert.equal(lines.length, 60);
  assert.equal(lines[59], "e99");
  assert.ok(!t.includes("nope") && !t.includes("zzz"));
  assert.equal(tail("x".repeat(900)).length, 500);
  assert.equal(tail(""), "(empty)");
});

test("log path uses year-month", () => {
  assert.equal(logPath("KH-AAAAA", new Date("2026-12-19T00:00:00Z")), "logs/2026-12/KH-AAAAA.txt");
});
