"""Local bridge: HTTP in, one command to the C++ process, JSON out."""
import json
import os
from pathlib import Path
import subprocess
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import webbrowser
import sys

from build_engine import build, ROOT

class Engine:
    def __init__(self, exe, env):
        self.process = subprocess.Popen([str(exe)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                        text=True, encoding="utf-8", bufsize=1, cwd=exe.parent, env=env)
        self.lock = threading.Lock()
    def send(self, command):
        with self.lock:
            self.process.stdin.write(command + "\n")
            self.process.stdin.flush()
            line = self.process.stdout.readline()
            if not line:
                raise RuntimeError("C++ simulator stopped")
            return json.loads(line)
    def close(self):
        if self.process.poll() is None:
            self.process.terminate()
            self.process.wait()

# Only allow known commands, never pass input to a shell.
def command(data):
    action = data.get("action")
    def number(key):
        value = data.get(key)
        if type(value) is not int:
            raise ValueError("Expected integer: " + key)
        return str(value)
    def option(key, choices):
        value = data.get(key)
        if value not in choices:
            raise ValueError("Invalid " + key)
        return value
    if action in ("state", "reset"):
        return action
    if action == "strategy":
        return "strategy " + option("strategy", ("rr", "least"))
    if action == "priority":
        return "priority " + option("mode", ("on", "off"))
    if action == "request":
        return " ".join((action, option("type", ("normal", "priority", "bulk")), number("work"), number("arg")))
    if action == "release":
        return " ".join((action, number("id"), number("work")))
    if action == "add":
        return " ".join((action, option("type", ("standard", "high", "low")), number("id"), number("capacity")))
    raise ValueError("Unknown action")

class Handler(BaseHTTPRequestHandler):
    def reply(self, code, body, mime):
        self.send_response(code)
        self.send_header("Content-Type", mime)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)
    def json_reply(self, code, data):
        self.reply(code, json.dumps(data).encode(), "application/json; charset=utf-8")
    def do_GET(self):
        if self.path in ("/", "/app.html"):
            self.reply(200, (ROOT / "app.html").read_bytes(), "text/html; charset=utf-8")
        elif self.path == "/api/state":
            try: self.json_reply(200, self.server.engine.send("state"))
            except Exception: self.json_reply(503, {"error": "C++ simulator unavailable"})
        else:
            self.reply(404, b"Not found", "text/plain")
    def do_POST(self):
        if self.path != "/api/action":
            self.json_reply(404, {"error": "Unknown endpoint"}); return
        try:
            length = int(self.headers.get("Content-Length", "0"))
            if not 0 < length <= 4096: raise ValueError("Invalid body length")
            data = json.loads(self.rfile.read(length))
            if not isinstance(data, dict): raise ValueError("Expected JSON object")
            self.json_reply(200, self.server.engine.send(command(data)))
        except (ValueError, TypeError) as error: self.json_reply(400, {"error": str(error)})
        except Exception: self.json_reply(503, {"error": "C++ simulator unavailable"})
    def log_message(self, format, *args):
        pass

if __name__ == "__main__":
    try:
        temporary, exe, env = build()
    except Exception as error:
        sys.exit("EdgeFlow build failed: " + str(error) + "\nSee build.log in the project folder.")
    if "--build-only" in sys.argv:
        temporary.cleanup()
        sys.exit(0)
    engine = None
    try:
        engine = Engine(exe, env)
        with ThreadingHTTPServer(("127.0.0.1", 8765), Handler) as http:
            http.engine = engine
            url = "http://127.0.0.1:8765"
            print("EdgeFlow running at " + url + " (Ctrl+C to stop)", flush=True)
            if "--no-browser" not in sys.argv: webbrowser.open(url)
            http.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        if engine is not None: engine.close()
        temporary.cleanup()
