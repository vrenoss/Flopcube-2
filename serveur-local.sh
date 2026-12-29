#!/bin/sh
set -eu
cd "$(dirname "$0")"
if [ ! -x .venv/bin/python ]; then python3 -m venv .venv; fi
if ! cmp -s server/requirements.txt .venv/installed.txt; then
    .venv/bin/python -m pip install -r server/requirements.txt
    cp server/requirements.txt .venv/installed.txt
fi
chmod +x verify
exec .venv/bin/python -m uvicorn server.api:app --host 127.0.0.1 --port 8000
