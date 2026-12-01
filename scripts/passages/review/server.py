"""Local review page for choosing the passage set.

Usage (from the repo root, after build_candidates.py):

    python3 -I scripts/passages/review/server.py [port] [--bilara <bilara-data checkout>]

Then open http://127.0.0.1:8765 (or the port given). Only this computer can reach it.

"Add sutta" on the page loads any sutta with a Sujato translation from the bilara-data
checkout: the one build_candidates.py last used, else scripts/passages/bilara-data, or
the one given with --bilara. It is added to candidates.json straight away, and
build_candidates.py keeps it on later runs.

Your choices save as you go to selections.json next to this script (the previous
version is kept as selections.json.bak). Each save bumps its "rev"; a page holding an
older rev (the file was changed by a script or another tab) is refused and asked to
reload, so it can't overwrite those changes. On the first run it starts from the
current passages-source.json, so the shipped passages appear as included, in order.
When you're done, export_source.py turns selections.json into passages-source.json.
"""
import json
import os
import re
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCE = os.path.join(os.path.dirname(HERE), "passages-source.json")
CANDIDATES = os.path.join(HERE, "candidates.json")
SELECTIONS = os.path.join(HERE, "selections.json")
PAGE = os.path.join(HERE, "index.html")
DEFAULT_BILARA = os.path.join(os.path.dirname(HERE), "bilara-data")

sys.path.insert(0, HERE)  # -I leaves the script's folder off the path
import build_candidates  # noqa: E402

BILARA = None      # set in main()
LIBRARY = None     # build_candidates.Library, loaded on the first add
ADD_LOCK = threading.Lock()
SAVE_LOCK = threading.Lock()


def seed_selections():
    with open(SOURCE, encoding="utf-8") as f:
        passages = json.load(f)["passages"]
    return {
        "version": 1,
        "order": [p["uid"] for p in passages],
        "suttas": {
            p["uid"]: {
                "status": "include",
                "id": p["id"],
                "shipped": True,
                "ranges": p["ranges"],
                "excerpt": p.get("excerpt"),
                "highlight": p.get("highlight", ""),
                "question": p.get("question", ""),
                "note": "",
            }
            for p in passages
        },
    }


def load_selections():
    if not os.path.exists(SELECTIONS):
        write_selections(seed_selections())
    with open(SELECTIONS, encoding="utf-8") as f:
        return json.load(f)


def write_selections(data):
    if os.path.exists(SELECTIONS):
        os.replace(SELECTIONS, SELECTIONS + ".bak")
    tmp = SELECTIONS + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(data, f, ensure_ascii=False, indent=2)
        f.write("\n")
    os.replace(tmp, SELECTIONS)


def valid(data):
    return (isinstance(data, dict) and isinstance(data.get("order"), list)
            and isinstance(data.get("suttas"), dict)
            and all(isinstance(v, dict) for v in data["suttas"].values()))


class Handler(BaseHTTPRequestHandler):
    def send(self, status, body, kind="application/json"):
        data = body if isinstance(body, bytes) else body.encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", kind + "; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.path in ("/", "/index.html"):
            with open(PAGE, "rb") as f:
                self.send(200, f.read(), "text/html")
        elif self.path == "/api/candidates":
            if not os.path.exists(CANDIDATES):
                self.send(404, json.dumps({"error": "Run build_candidates.py first."}))
                return
            with open(CANDIDATES, "rb") as f:
                self.send(200, f.read())
        elif self.path == "/api/selections":
            self.send(200, json.dumps(load_selections(), ensure_ascii=False))
        else:
            self.send(404, json.dumps({"error": "not found"}))

    def read_json(self):
        """The request body, or None after sending an error. Only the page itself may write."""
        origin = self.headers.get("Origin", "")
        if origin and not re.fullmatch(r"http://(127\.0\.0\.1|localhost):\d+", origin):
            self.send(403, json.dumps({"error": "forbidden"}))
            return None
        try:
            return json.loads(self.rfile.read(int(self.headers.get("Content-Length", 0))))
        except ValueError:
            self.send(400, json.dumps({"error": "bad JSON"}))
            return None

    def do_POST(self):
        if self.path != "/api/add":
            self.send(404, json.dumps({"error": "not found"}))
            return
        data = self.read_json()
        if data is None:
            return
        status, body = add_sutta(str(data.get("ref", "")) if isinstance(data, dict) else "")
        self.send(status, json.dumps(body, ensure_ascii=False))

    def do_PUT(self):
        if self.path != "/api/selections":
            self.send(404, json.dumps({"error": "not found"}))
            return
        data = self.read_json()
        if data is None:
            return
        if not valid(data):
            self.send(400, json.dumps({"error": "unexpected shape"}))
            return
        with SAVE_LOCK:
            rev = load_selections().get("rev", 0)
            if data.get("rev", 0) != rev:
                self.send(409, json.dumps({"error": "selections.json changed outside this page. Reload to see it; your last change wasn't saved."}))
                return
            data["rev"] = rev + 1
            write_selections(data)
        self.send(200, json.dumps({"ok": True, "rev": rev + 1}))

    def log_message(self, fmt, *args):
        if not self.path.startswith("/api/selections"):
            super().log_message(fmt, *args)


def add_sutta(ref):
    """(status, body) for "Add sutta": the candidate for ref, appended to candidates.json if new."""
    global LIBRARY
    uid = build_candidates.parse_ref(ref)
    if not uid:
        return 400, {"error": f"Couldn't read “{ref.strip()}”. Try a reference like MN 21, SN 56.11 or Snp 1.8."}
    with ADD_LOCK:
        if LIBRARY is None:
            if not BILARA or not os.path.isdir(BILARA):
                return 500, {"error": f"No bilara-data checkout at {BILARA}. See the top of build_passages.py."}
            LIBRARY = build_candidates.Library(BILARA)
        found = LIBRARY.resolve(uid)
        if not found:
            return 404, {"error": f"No Sujato translation of {build_candidates.display_ref(uid)} in bilara-data."}
        with open(CANDIDATES, encoding="utf-8") as f:
            candidates = json.load(f)
        existing = next((c for c in candidates["suttas"] if c["uid"] == found), None)
        if existing:
            return 200, {"sutta": existing, "existing": True}
        sutta = build_candidates.candidate(LIBRARY, found, added=True)
        candidates["suttas"].append(sutta)
        tmp = CANDIDATES + ".tmp"
        with open(tmp, "w", encoding="utf-8") as f:
            json.dump(candidates, f, ensure_ascii=False)
        os.replace(tmp, CANDIDATES)
        return 200, {"sutta": sutta, "existing": False}


def default_bilara():
    try:
        with open(CANDIDATES, encoding="utf-8") as f:
            used = json.load(f).get("bilara")
        if used and os.path.isdir(used):
            return used
    except (OSError, ValueError):
        pass
    return DEFAULT_BILARA


def main(argv):
    global BILARA
    args = argv[1:]
    if "--bilara" in args:
        i = args.index("--bilara")
        BILARA = os.path.abspath(args[i + 1])
        del args[i: i + 2]
    else:
        BILARA = default_bilara()
    port = int(args[0]) if args else 8765
    load_selections()
    server = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    print(f"Passage review: http://127.0.0.1:{port}  (Ctrl-C to stop)", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
