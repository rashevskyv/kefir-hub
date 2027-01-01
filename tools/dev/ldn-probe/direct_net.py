"""The PC side of the direct link: answers GET /.hub/direct with the PC's own Wi-Fi network.
The network starts at the first request and ends when nobody took data for IDLE seconds.
Windows: ap.exe (ap.cs, Wi-Fi Direct with legacy clients). Linux: NetworkManager's hotspot.
"""
import json, os, secrets, string, subprocess, sys, threading, time
from pathlib import Path

PATH = "/.hub/direct"
IDLE = 90       # the console needs up to 25 s to join, and some seconds between two files
START = 20      # the console waits 25 s for the answer, a USB adapter on Linux needs 16 s
SETTLE = 2      # the console scans at once, and repeats a scan that missed a new network only 10 s later
OWN = ("192.168.137.", "10.42.")  # the addresses in a network of a Windows and of a Linux PC
LETTERS = string.ascii_letters + string.digits
CON = "hub-direct"  # the name of the hotspot in NetworkManager
# Linux: a Switch found 36 each time and 149 never
CHANNEL, WIDTH = 36, "80mhz"


def _nmcli(*args, stdin=""):
    return subprocess.run(["nmcli", *args], check=True, capture_output=True, text=True, timeout=START, input=stdin).stdout


def _country():
    """the country of the time zone: Linux keeps quiet on 5 GHz until it knows the country"""
    zone = os.path.realpath("/etc/localtime").partition("zoneinfo/")[2]
    for line in Path("/usr/share/zoneinfo/zone.tab").read_text().splitlines():
        if not line.startswith("#") and line.split("\t")[2] == zone:
            return line.split("\t")[0]
    return ""


def _set_country(wifi):
    bus, top = "fi.w1.wpa_supplicant1", "/fi/w1/wpa_supplicant1"
    call = lambda *a: subprocess.run(["busctl", *a], check=True, capture_output=True, text=True, timeout=START).stdout
    path = call("call", bus, top, bus, "GetInterface", "s", wifi).split('"')[1]
    if call("get-property", bus, path, bus + ".Interface", "Country").split('"')[1] in ("", "00") and _country():
        call("set-property", bus, path, bus + ".Interface", "Country", "s", _country())


def _linux_hotspot(ssid, key, say):
    """the address of this computer in the new network, None: no way to make one"""
    # ponytail: NetworkManager only, hostapd when somebody needs a system without it
    ways = [x.split(":") for x in _nmcli("-t", "-f", "TYPE,STATE,DEVICE", "dev").splitlines()]
    wifi = [w[2] for w in ways if w[0] == "wifi" and w[1] not in ("unavailable", "unmanaged")]
    if not wifi or not any(w[:2] == ["ethernet", "connected"] for w in ways):
        say("direct network: needs a Wi-Fi adapter and a cable, the hotspot takes the adapter off the home network")
        return None
    try:
        _set_country(wifi[0])
    except (OSError, subprocess.SubprocessError, IndexError) as e:
        say(f"direct network: the country is not set: {e}")
    subprocess.run(["nmcli", "con", "delete", CON], capture_output=True)
    sec = "802-11-wireless-security."
    _nmcli("con", "add", "type", "wifi", "ifname", wifi[0], "con-name", CON, "autoconnect", "no", "ssid", ssid,
           "802-11-wireless.mode", "ap", "802-11-wireless.band", "a", "802-11-wireless.channel", str(CHANNEL),
           "802-11-wireless.channel-width", WIDTH, "802-11-wireless.powersave", "2", "ipv4.method", "shared", "ipv6.method", "disabled",
           sec + "key-mgmt", "wpa-psk", sec + "proto", "rsn", sec + "pairwise", "ccmp", sec + "group", "ccmp",
           sec + "pmf", "1", sec + "psk-flags", "2")
    # the key goes over stdin: a command line is open to every program
    _nmcli("con", "up", CON, "passwd-file", "/dev/stdin", stdin=f"{sec}psk:{key}\n")
    return _nmcli("-g", "IP4.ADDRESS", "con", "show", CON).split("/")[0].strip()


def _ap_exe():
    """ap.cs next to this file, built by the compiler that every Windows 10 and 11 has"""
    src, exe = Path(__file__).with_name("ap.cs"), Path(__file__).with_name("ap.exe")
    if not exe.exists() or exe.stat().st_mtime < src.stat().st_mtime:
        net = Path(os.environ["WINDIR"]) / "Microsoft.NET/Framework64/v4.0.30319"
        meta = Path(os.environ["WINDIR"]) / "System32/WinMetadata"
        refs = [net / f"System.Runtime{x}.dll" for x in ("", ".WindowsRuntime", ".InteropServices.WindowsRuntime")]
        refs += [meta / f"Windows.{x}.winmd" for x in ("Foundation", "Devices", "Security", "Networking", "Storage")]
        subprocess.run([net / "csc.exe", "/nologo", f"/out:{exe}", *(f"/r:{r}" for r in refs), src],
                       check=True, capture_output=True, creationflags=subprocess.CREATE_NO_WINDOW)
    return exe


class DirectNet:
    def __init__(self, say=print):
        self.say, self.lock, self.proc, self.used, self.offer = say, threading.Lock(), None, 0.0, None

    def touch(self):  # call it while data goes out
        self.used = time.time()

    def answer(self, client=""):
        """the json for the console, None: no network on this PC or the console is in it already"""
        if client.startswith(OWN):
            return None
        with self.lock:
            self.touch()
            if not (self.proc and self.proc.poll() is None):
                self.offer = None
                try:
                    self.offer = self._start()
                except (OSError, subprocess.SubprocessError) as e:
                    self.say(f"direct network: {e}")
                self.touch()  # the start took its time
                if self.offer:
                    threading.Thread(target=self._watch, args=(self.proc,), daemon=True).start()
            return json.dumps(self.offer).encode() if self.offer else None

    def stop(self):
        with self.lock:
            self._stop()

    def _start(self):
        ssid = "Hub-" + "".join(secrets.choice(LETTERS) for _ in range(8))
        key = "".join(secrets.choice(LETTERS) for _ in range(24))
        if sys.platform == "win32":
            # the key goes over stdin: a command line is open to every program
            self.proc = subprocess.Popen([_ap_exe()], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                         text=True, creationflags=subprocess.CREATE_NO_WINDOW)
            self.proc.stdin.write(f"{ssid}\n{key}\n")
            self.proc.stdin.flush()
            timer = threading.Timer(START, self.proc.kill)
            timer.start()
            up = any("Started" in line for line in iter(self.proc.stdout.readline, ""))  # stops at the first one
            timer.cancel()
            if not up:
                self._stop()
                return None
            threading.Thread(target=self.proc.stdout.read, daemon=True).start()
            host = "192.168.137.1"  # Windows gives this address to every network that it shares
        else:
            host = _linux_hotspot(ssid, key, self.say)
            if not host:
                return None
            self.proc = subprocess.Popen(["sleep", "infinity"])  # only its life is used
        self.say("direct network: on")
        time.sleep(SETTLE)
        return {"ssid": ssid, "key": key, "host": host}

    def _stop(self):
        if self.proc and self.proc.poll() is None:
            self.proc.kill()
            self.proc.wait()
            if sys.platform != "win32":
                subprocess.run(["nmcli", "con", "delete", CON], capture_output=True)
            self.say("direct network: off")
        self.proc = None

    def _watch(self, proc):
        while proc.poll() is None:
            time.sleep(2)
            with self.lock:
                if proc is self.proc and time.time() - self.used > IDLE:
                    self._stop()


if __name__ == "__main__":  # a check by hand: starts the network, waits, stops it
    net = DirectNet()
    offer = json.loads(net.answer() or b"{}")
    assert set(offer) == {"ssid", "key", "host"} and len(offer["key"]) == 24, "no network"
    assert json.loads(net.answer()) == offer, "the second answer is another network"
    net.stop()
    assert net.proc is None
    print("ok")
