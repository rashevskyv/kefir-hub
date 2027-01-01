"""A game server with the direct network for Kefir Hub, only the standard library: Windows, Linux, macOS.
usage: python serve.py <file> ... [--port 8099] [--idle 90]
Add http://<address of this computer>:8099 to the Hub's sources. The log goes to the screen.
"""
import argparse, html, re, threading, time, urllib.parse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

import direct_net

STEP = 4 << 20
sent = 0
lock = threading.Lock()


def say(text):
    now = time.time()
    print(f"{time.strftime('%H:%M:%S', time.localtime(now))}.{int(now * 10) % 10} {text}", flush=True)


def parse_range(value, size):
    """(first, last) of a Range header, None: the whole file, False: outside of the file"""
    m = re.fullmatch(r"bytes=(\d*)-(\d*)", value or "")
    if not m or not (m[1] or m[2]):
        return None
    first = int(m[1]) if m[1] else max(0, size - int(m[2]))
    last = min(int(m[2]), size - 1) if m[1] and m[2] else size - 1
    return (first, last) if first <= last else False


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *args):
        pass

    def reply(self, code, body=b"", **headers):
        self.send_response(code)
        for name, value in {"Content-Length": len(body), **headers}.items():
            self.send_header(name.replace("_", "-"), str(value))
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(body)

    def do_GET(self):
        global sent
        who = self.client_address[0]
        name = urllib.parse.unquote(urllib.parse.urlsplit(self.path).path).lstrip("/")
        if self.path == direct_net.PATH:
            body = net.answer(who)
            say(f"{who} asks for the direct network: {'yes' if body else 'no'}")
            return self.reply(200 if body else 404, body or b"")
        if not name:
            rows = "".join(f'<a href="{urllib.parse.quote(n)}">{html.escape(n)}</a><br>\n' for n in files)
            return self.reply(200, f"<html><body>\n{rows}</body></html>".encode(), Content_Type="text/html; charset=utf-8")
        if name not in files:
            return self.reply(404)
        size = files[name].stat().st_size
        part = parse_range(self.headers.get("Range"), size)
        if part is False:
            return self.reply(416, Content_Range=f"bytes */{size}")
        first, last = part or (0, size - 1)
        self.send_response(206 if part else 200)
        self.send_header("Accept-Ranges", "bytes")
        self.send_header("Content-Length", str(last - first + 1))
        if part:
            self.send_header("Content-Range", f"bytes {first}-{last}/{size}")
        self.end_headers()
        if self.command == "HEAD":
            return
        start = time.time()
        say(f"GET {who} {first}-{last}")
        try:
            with open(files[name], "rb") as f:
                while first <= last:
                    n = self.connection.sendfile(f, first, min(STEP, last - first + 1))
                    if not n:
                        break
                    first += n
                    net.touch()
                    with lock:
                        sent += n
        except OSError:
            self.close_connection = True  # the Hub drops a connection that it does not need any more
        say(f"END {who} {first}-{last} {time.time() - start:.1f}s")

    do_HEAD = do_GET


class Server(ThreadingHTTPServer):
    daemon_threads = True

    def handle_error(self, request, client_address):
        pass  # the Hub drops a connection that it does not need any more


def meter():
    last = sent
    while True:
        time.sleep(1)
        now = sent
        if now != last:
            say(f"  {(now - last) / 1e6:6.1f} MB/s  total {now / 1e6:.0f} MB")
        last = now


if __name__ == "__main__":
    assert parse_range("bytes=0-0", 10) == (0, 0) and parse_range("bytes=4-", 10) == (4, 9) and parse_range("bytes=-3", 10) == (7, 9)
    assert parse_range(None, 10) is None and parse_range("bytes=10-", 10) is False
    args = argparse.ArgumentParser()
    args.add_argument("file", nargs="+", type=Path)
    args.add_argument("--port", type=int, default=8099)
    args.add_argument("--idle", type=int, default=direct_net.IDLE)
    args = args.parse_args()
    files = {f.name: f for f in args.file}
    direct_net.IDLE = args.idle
    net = direct_net.DirectNet(say)
    threading.Thread(target=meter, daemon=True).start()
    say(f"serving {len(files)} file(s) on port {args.port}")
    try:
        Server(("", args.port), Handler).serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        net.stop()
