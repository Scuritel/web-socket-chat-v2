#!/usr/bin/env python3
import sys

import requests

API = sys.argv[1] if len(sys.argv) > 1 else "http://localhost:3000/api/commands"

resp = requests.get(API, timeout=5)
resp.raise_for_status()
js = resp.json()
commands = js.get("commands") if isinstance(js, dict) else js
for c in commands:
    print(f"{c.get('id', c.get('name'))}: {c.get('description')}")
