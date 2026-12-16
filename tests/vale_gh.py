#!/usr/bin/env python3
# Vale-gh testeille: GitHubin contents-rajapinta kansiossa $VALE_GH_DIR.
import base64, hashlib, json, os, sys
d = os.environ["VALE_GH_DIR"]
a = sys.argv[1:]
if a[:1] != ["api"]:
    sys.exit(2)
a = a[1:]
method = "GET"
if a[:1] == ["-X"]:
    method, a = a[1], a[2:]
path, rest = a[0], a[1:]
fields = {}
i = 0
while i < len(rest):
    if rest[i] == "-f":
        k, v = rest[i + 1].split("=", 1); fields[k] = v; i += 2
    else:
        i += 1
name = path.split("/contents", 1)[1].lstrip("/")
from urllib.parse import unquote
name = unquote(name)
def sha(b): return hashlib.sha1(b).hexdigest()
def files(): return sorted(f for f in os.listdir(d) if not f.startswith("."))
if method == "GET" and name == "":
    if os.path.exists(os.path.join(d, ".empty")) and not files():
        sys.stderr.write("gh: This repository is empty. (HTTP 404)\n"); sys.exit(1)
    print(json.dumps([{"name": f, "type": "file", "sha": sha(open(os.path.join(d, f), "rb").read())} for f in files()]))
elif method == "GET":
    p = os.path.join(d, name)
    if not os.path.exists(p):
        sys.stderr.write("gh: Not Found (HTTP 404)\n"); sys.exit(1)
    b = open(p, "rb").read()
    print(json.dumps({"content": base64.encodebytes(b).decode(), "sha": sha(b)}))
elif method == "PUT":
    body = json.loads(sys.stdin.read())
    p = os.path.join(d, name)
    if os.path.exists(p) and body.get("sha") != sha(open(p, "rb").read()):
        sys.stderr.write("gh: does not match (HTTP 409)\n"); sys.exit(1)
    b = base64.b64decode(body["content"])
    open(p, "wb").write(b)
    print(json.dumps({"content": {"sha": sha(b)}}))
elif method == "DELETE":
    p = os.path.join(d, name)
    if not os.path.exists(p):
        sys.stderr.write("gh: Not Found (HTTP 404)\n"); sys.exit(1)
    os.remove(p); print("{}")
