# Kefir Hub report relay

A Cloudflare Worker. Kefir Hub sends an error report to it; it files the report in the private GitHub
repository `rashevskyv/kefir-hub-reports` as an issue (one issue per error) and answers with a report ID.
The Hub holds no token: the relay holds the GitHub App key as a Worker secret.

Endpoint: `https://report.customfw.xyz/v1/report`

## Protocol KHR1 (the contract between the Hub and the relay)

### Request

`POST /v1/report`, `Content-Type: text/plain; charset=utf-8`, `User-Agent: KefirHub/<hub>`.
Body: at most 128 KiB (the relay answers 413 above it). UTF-8 text, LF line ends.
A request that carries an `Origin` header is refused with 403: the Hub never sends one, a web page always does.

```
KHR1
key: value
key: value

<free text: the log part>
```

Line 1 is the literal `KHR1`. Then header lines `key: value`, then one empty line, then the log part
(may be empty). A header value is one line: the Hub replaces CR and LF in a value with a space.
The relay rejects (400) an unknown first line, a header line without `: `, an unknown key, a repeated key,
a missing required key, or a value over its cap. Bytes that are not valid UTF-8 are replaced, not rejected.
Caps: the Hub cuts a value to its cap in UTF-8 bytes (at a character boundary); the relay checks the cap in
UTF-16 units, which is never stricter.

| key | required | cap | value |
|---|---|---|---|
| `kind` | yes | - | `error` or `manual` |
| `hub` | yes | 32 | Hub version, `^\d+\.\d+\.\d+$` |
| `hub_hash` | no | 64 | version with the commit hash |
| `code` | for `error` | 10 | `^0x[0-9A-F]{8}$` (upper case hex) |
| `code_name` | no | 64 | `SphairaError_NroBadMagic`, `^[A-Za-z0-9_]+$` |
| `module` | no | 64 | text shown as the module |
| `site` | no | 96 | call site, `file.cpp:123` (base name, no folder) |
| `message` | no | 600 | the text of the error box (may be localized) |
| `fw` | no | 32 | system firmware |
| `ams` | no | 32 | Atmosphère version |
| `kefir` | no | 32 | Kefir version |
| `model` | no | 48 | console model |
| `mode` | no | - | `app` or `applet` |
| `emummc` | no | - | `0` or `1` |
| `lang` | no | 16 | UI language code |
| `note` | no | 600 | text typed by the user (`manual`) |

The log part is made by the Hub from sections, each started by a line `==== <name> ====`
(`errors.txt`, `log.txt`). The Hub removes private data before it sends (see "Redaction").
The relay treats every value and the log part as untrusted text.

### Response

`200`, `text/plain; charset=utf-8`, the same `key: value` lines:

```
id: KH-7F3Q2
status: new
```

| key | value |
|---|---|
| `id` | `KH-` + 5 characters of `0123456789ABCDEFGHJKMNPQRSTVWXYZ` (random) |
| `status` | `new` (issue created), `known` (issue exists), `fixed` (fixed in a newer Hub) |
| `fixed_in` | only with `status: fixed`: the Hub version that has the fix |

Other answers: `400` bad report, `403` request with `Origin`, `404` other path, `405` other method, `413` too large,
`429` rate limit, `502` GitHub refused. The Hub treats every answer that is not 200 as "not sent";
it shows a short line, never an error box.

### Fingerprint and grouping (relay)

- `fp` = the first 12 hex characters of SHA-256 of `<code>|<site file>`; `<site file>` is `site` without
  `:line` (empty when there is no `site`). The line number and the message are not part of it: the line
  moves with every version and the message is localized.
- `kind: manual` reports are never grouped: each one is a new issue with the label `manual`.
- The issue of a fingerprint carries the label `fp:<fp>`. The relay finds it with
  `GET /repos/{repo}/issues?labels=fp:<fp>&state=all`. No other state store.
- No issue: create one (labels `auto-report`, `fp:<fp>`), upload the log to
  `logs/<YYYY-MM>/<id>.txt` in the same repository, answer `new`.
- Open issue: update the counter in the issue body (no comment: an edit sends no notification), add the
  Hub version to the list when it is new, upload the log while the issue has fewer than 5 logs, and for the first report of each new Hub version.
  Answer `known`.
- Closed issue with a label `fixed-in:<version>`: a report from an older Hub writes nothing and gets
  `fixed` + `fixed_in`. A report from that version or a newer one reopens the issue, adds a comment
  (version, id, link to the log) and gets `known`.
- Closed issue without that label: writes nothing, answer `known`.
- With several `fixed-in:` labels the highest version counts. A reopen always uploads its log.
- The state the relay needs later lives in one HTML comment in the issue body:
  `<!-- khr count=37 logs=3 versions=0.14.733,0.14.734 ids=KH-7F3Q2,KH-0ABCD -->`
  (`ids`: the last 30 report IDs, newest last). Text the owner writes before or after that comment is kept.
  A missing comment is added again at the end of the body, starting from this report.
- A report ID can be traced while its issue is open: by the log file name, or by `ids` in the state comment.
  A report that writes nothing (`fixed`, or a closed issue) leaves no trace.
- A failed log upload does not fail the report: the issue is created or updated without the log link.
- The count is approximate: two reports of one issue at the same instant can count as one.

### Redaction (Hub, before sending)

Applied to the log part and to `message`/`note`. The rules, as the Hub code applies them:
- URL with a host that is not on the Hub's list of public hosts -> `scheme://***` (user info, host, port, path, query and fragment all go). The user info ends at the last `@` of the URL, so a password may contain `/`, `?` or `#`.
- URL with a public host: user info -> `***@`, query -> `?***`, fragment -> `#***`. Host, port and path stay.
- IPv4 address -> `***`. FTP passive address `(a,b,c,d,e,f)` -> `***`.
- e-mail address, and `user@<IPv4>` -> `***`
- console serial number -> `***`
- the value after `password`, `passwd`, `pass`, `secret`, `authorization` (followed by `=` or `:`) -> `***` to the end of the line; after `token`, `apikey`, `key`, `serial` -> `***` to the next white space. A quoted value ends at its closing quote (`\"` stays inside) or at the end of the line. The word starts at a word boundary or after `_` or `-` (`master_key` is masked, `hotkey` is not).
- everything after `device_id` on the same line, and after `[USER] created `, `[USER] deleted `, `last remaining profile ` -> `***`
- account IDs: `0x` + 32 hex digits, the dashed form `8-4-4-4-12`, the token after `uid`, the hex number after `nas` -> `***`. A bare 32-hex value (rights ID, NCA ID, md5) stays.
- in a file name that contains `.kefir-user` (a profile backup), the name before it -> `***`; folder and extension stay

## Deploy

Run all commands in Windows PowerShell 5.1, in `D:\git\dev\kefir-hub\tools\report-relay`. Node 22 and a Cloudflare account with the zone `customfw.xyz` are needed. The private repository `rashevskyv/kefir-hub-reports` must exist.

Short way: do steps 1-3, then start `setup.bat`. It does steps 4-10: it finds the installation ID, checks the permissions, signs in to Cloudflare, deploys, sets the secrets, sends the test report and offers to delete the key file.

1. Create the GitHub App: GitHub -> Settings -> Developer settings -> GitHub Apps -> New GitHub App.
   - Name: `Kefir Hub Reports`. Homepage URL: any URL (the repository URL is fine).
   - Webhook: clear "Active". No callback URL.
   - Repository permissions: Issues = Read and write, Contents = Read and write, Metadata = Read-only.
   - "Where can this app be installed": Only on this account.
2. On the App page: copy the **App ID** (top of "About"). Create a key: Credentials -> Key pairs -> New key (older page: "Private keys" -> "Generate a private key"). A `.pem` file downloads.
3. Install the App: App page -> "Install App" -> your account -> "Only select repositories" -> `kefir-hub-reports` only.
4. Find the **installation ID**: after the install, the browser URL is `https://github.com/settings/installations/<NUMBER>`. The number is the installation ID.
5. Key format: GitHub gives PKCS#1 (`BEGIN RSA PRIVATE KEY`). WebCrypto accepts only PKCS#8. The relay converts PKCS#1 itself, so the downloaded file works as is. To convert it by hand anyway:
   `openssl pkcs8 -topk8 -inform PEM -outform PEM -nocrypt -in app.pem -out app-pkcs8.pem`
6. `npx wrangler login` (opens the browser).
7. `npx wrangler deploy`. The Worker must exist before the secrets can be set. Wrangler creates the DNS record and certificate for `report.customfw.xyz` (the name must not already have a CNAME record). Until the secrets are set, every report answers 502.
8. Set the secrets. The first two commands ask for the value. The key is piped from the file (`<` does not work in PowerShell 5.1):
   ```
   npx wrangler secret put GITHUB_APP_ID
   npx wrangler secret put GITHUB_INSTALLATION_ID
   Get-Content C:\path\to\app.pem -Raw | npx wrangler secret put GITHUB_APP_PRIVATE_KEY
   ```
9. Delete the downloaded `.pem` file from the disk.
10. Test. One command; it writes the body with LF line ends and sends it:
    ```
    [IO.File]::WriteAllText("$env:TEMP\khr-test.txt", "KHR1`nkind: manual`nhub: 0.0.1`nnote: relay test`n`n==== log.txt ====`nhello`n", (New-Object Text.UTF8Encoding $false)); curl.exe -i -X POST https://report.customfw.xyz/v1/report -H "Content-Type: text/plain; charset=utf-8" --data-binary "@$env:TEMP\khr-test.txt"
    ```
    Expected answer: `HTTP/1.1 200 OK`, then an empty line, then
    ```
    id: KH-xxxxx
    status: new
    ```
    A new issue `Manual report KH-xxxxx: relay test` (label `manual`) appears in the reports repository, and `logs/<YYYY-MM>/KH-xxxxx.txt` holds `hello`. Close that issue afterwards.
11. After the first deploy, open the Cloudflare dashboard -> Workers & Pages -> `kefir-hub-report-relay` -> Metrics and check the CPU time of a report. The free plan allows 10 ms of CPU per request; the JWT signing and the SHA-256 are the heavy parts.

Tests of the code: `node --test` in the same folder (no install needed).

Limits:
- 128 KiB per body.
- 10 requests per minute per client IP per Cloudflare location (an IPv6 client counts by its /64 prefix). This is the Workers Rate Limiting binding `RATE_LIMITER` in `wrangler.toml`; its counter is approximate and not global.
- At most 20 new issues per hour per Worker instance (answer 429). It is a soft cap: every instance counts alone, so it is not a global limit.
- After a 403 or 429 from GitHub the relay answers 502 without calling GitHub until the `retry-after` time (60 s when absent) has passed.
- Every report of an open issue costs one GitHub write; GitHub's secondary limit is a few hundred writes per hour.
- Two first reports of one error at the same instant can create two issues.
- The report count in an issue is approximate: two reports of one issue at the same instant can count as one, because the relay reads and writes the issue body without a lock.
- A report ID can be traced only as the protocol states: while its issue is open, by the log file name or by `ids` in the state comment (the last 30 IDs). A report that writes nothing (`fixed`, or a closed issue) leaves no trace.

## Working the queue

- Every distinct error is one issue with labels `auto-report` and `fp:<fingerprint>`. The first line of the body shows the report count and the Hub versions.
- To mark an issue fixed: add the label `fixed-in:<version>` (for example `fixed-in:0.14.740`) and close the issue. Reports from older Hubs then get `fixed` and write nothing. A report from that version or newer reopens the issue with a comment. With several `fixed-in:` labels the highest version counts.
- Close without the label to mute an issue: later reports write nothing.
- If an issue is reopened and closed again, change the `fixed-in:` label to the new version.
- Manual reports have the label `manual` and are never grouped.
- Logs are in `logs/<YYYY-MM>/<id>.txt` in the reports repository; the issue body links to them (at most 5 per issue, a reopen always adds one). If GitHub refuses a log upload, the issue is still filed, without the link.
- You may write your own text in an issue body before or after the line `<!-- khr ... -->`; the relay keeps it. Do not edit the comment itself.
