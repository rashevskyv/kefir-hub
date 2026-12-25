// One-time setup of the relay on the owner's PC (setup.bat starts it): Cloudflare login, deploy, secrets, test report.
// The App key goes from the file straight to Cloudflare. It is never shown and never saved by this script.
import { spawnSync } from "node:child_process";
import { existsSync, readdirSync, readFileSync, rmSync, statSync } from "node:fs";
import { homedir } from "node:os";
import { join } from "node:path";
import { createInterface } from "node:readline/promises";
import { appJwt } from "./src/github.js";

const REPO = "rashevskyv/kefir-hub-reports";
const URL_REPORT = "https://report.customfw.xyz/v1/report";
/** One question. Closed at once, so that wrangler can use the console after it. */
async function ask(text) {
  const rl = createInterface({ input: process.stdin, output: process.stdout });
  const answer = await rl.question(text);
  rl.close();
  return answer.trim();
}
const stop = (text) => { console.log(`\nСТОП: ${text}`); process.exit(1); };

/** Runs wrangler. With `input` the text goes to its stdin. */
function wrangler(args, input) {
  const r = spawnSync(`npx --yes wrangler@4 ${args}`, { shell: true, input, stdio: [input === undefined ? "inherit" : "pipe", "inherit", "inherit"] });
  return r.status === 0;
}

async function github(path, jwt) {
  const r = await fetch(`https://api.github.com${path}`, {
    headers: { Authorization: `Bearer ${jwt}`, Accept: "application/vnd.github+json", "User-Agent": "kefir-hub-report-relay" },
  });
  if (r.status === 401 || r.status === 404) stop("GitHub не прийняв App ID або ключ. Перевірте, що App ID і файл .pem належать одному App.");
  if (!r.ok) stop(`GitHub відповів ${r.status} на ${path}.`);
  return r.json();
}

function newestKey() {
  const found = [];
  for (const dir of ["D:/Downloads", join(homedir(), "Downloads")]) {
    if (!existsSync(dir)) continue;
    for (const name of readdirSync(dir)) if (name.endsWith(".pem")) found.push(join(dir, name));
  }
  return found.sort((a, b) => statSync(b).mtimeMs - statSync(a).mtimeMs)[0];
}

console.log("1/5  Ключ GitHub App");
const appId = await ask("App ID (число зі сторінки App): ");
if (!/^\d+$/.test(appId)) stop("App ID має бути числом.");
let file = newestKey();
const typed = await ask(file ? `Файл ключа: ${file}\nEnter = так, або перетягніть сюди інший файл: ` : "Перетягніть сюди файл .pem і натисніть Enter: ");
if (typed) file = typed.replace(/^"|"$/g, "");
if (!file || !existsSync(file)) stop("файл ключа не знайдено.");
const pem = readFileSync(file, "utf8");
const jwt = await appJwt(appId, pem).catch(() => stop("цей файл не схожий на ключ GitHub App."));

console.log("\n2/5  Перевірка App на GitHub");
const inst = (await github("/app/installations", jwt)).find((i) => i.account.login === REPO.split("/")[0]);
if (!inst) stop("App ще не встановлено. На сторінці App натисніть Install App, потім запустіть setup.bat знову.");
if (inst.repository_selection !== "selected") stop("App встановлено на всі репозиторії. Залиште лише kefir-hub-reports.");
if (inst.permissions.issues !== "write" || inst.permissions.contents !== "write") stop("App потребує прав Issues і Contents: Read and write.");
console.log("App встановлено, права правильні.");

console.log("\n3/5  Вхід у Cloudflare (відкриється браузер, натисніть Allow)");
if (!wrangler("login")) stop("вхід у Cloudflare не вдався.");

console.log("\n4/5  Запуск сервера");
if (!wrangler("deploy")) stop("сервер не запустився. Текст помилки вище.");
const secrets = { GITHUB_APP_ID: appId, GITHUB_INSTALLATION_ID: String(inst.id), GITHUB_APP_PRIVATE_KEY: pem };
if (!wrangler("secret bulk", JSON.stringify(secrets))) stop("ключ не передано на сервер. Текст помилки вище.");

console.log("\n5/5  Пробний звіт (адреса може запрацювати за кілька хвилин)");
let answer = "";
for (let i = 0; i < 20 && !answer; i++) {
  try {
    const r = await fetch(URL_REPORT, {
      method: "POST",
      headers: { "Content-Type": "text/plain; charset=utf-8" },
      body: "KHR1\nkind: manual\nhub: 0.0.1\nnote: relay test\n\n==== log.txt ====\nhello\n",
      signal: AbortSignal.timeout(15_000),
    });
    const text = await r.text();
    if (r.ok && text.startsWith("id: ")) answer = text;
    else console.log(`  відповідь ${r.status}, чекаю...`);
  } catch {
    console.log("  адреса ще не працює, чекаю...");
  }
  if (!answer) await new Promise((done) => setTimeout(done, 15_000));
}
if (!answer) stop("сервер запущено, але пробний звіт не пройшов. Покажіть це вікно агенту.");
console.log(`\nГОТОВО. Сервер прийняв звіт:\n${answer}\nВін лежить тут: https://github.com/${REPO}/issues`);
if ((await ask("\nФайл ключа на ПК більше не потрібен. Видалити його? Enter = так, n = ні: ")).toLowerCase() !== "n") rmSync(file);
