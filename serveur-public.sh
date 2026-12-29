#!/bin/sh
set -eu
cd "$(dirname "$0")"
umask 077
for tool in tailscale curl sudo; do
    command -v "$tool" >/dev/null || { echo "Commande manquante : $tool"; exit 1; }
done
py=.venv/bin/python
[ -x "$py" ] && [ -f server/api.py ] && [ -x ./verify ] || {
    echo "Place ce lanceur dans le projet où serveur-local.sh fonctionne. Lance d'abord le serveur local une fois puis arrête-le."; exit 1; }
dns=$(tailscale status --json | "$py" -c 'import json,sys,re
s=json.load(sys.stdin)
d=s["Self"]["DNSName"].rstrip(".")
if s["BackendState"]!="Running" or not re.fullmatch(r"[a-zA-Z0-9.-]+\.ts\.net",d): sys.exit("Vérifie sudo tailscale up")
print(d)')
url="https://$dns"
echo "Adresse du serveur : $url"
if ! grep -Fq "\"$url\"" community.c; then
    echo "Adresse différente ou source absente. Teste le client avec FLOPCUBE_API=$url ./app"
fi
"$py" -c 'import socket
with socket.socket() as s:
    try: s.bind(("127.0.0.1",8000))
    except OSError: raise SystemExit("Port 8000 occupé. Arrête le serveur local avec Ctrl+C puis relance.")'
"$py" -m uvicorn server.public:app --host 127.0.0.1 --port 8000 --limit-concurrency 32 --no-access-log &
pid=$!
cleanup() { kill "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :; }
trap cleanup EXIT
trap 'exit 130' INT TERM HUP
i=0
until curl --noproxy '*' -fs --max-time 2 http://127.0.0.1:8000/levels | "$py" -c 'import sys,json
try: ok=isinstance(json.load(sys.stdin),list)
except ValueError: ok=False
sys.exit(not ok)'; do
    kill -0 "$pid" 2>/dev/null || exit 1
    i=$((i+1)); [ "$i" -lt 20 ] || { echo "API locale indisponible"; exit 1; }
    sleep 1
done
kill -0 "$pid"
echo "API locale OK. Publication HTTPS via Funnel. Laisse ce terminal ouvert. Ctrl+C pour arrêter."
echo "Test dans un autre terminal : curl -i $url/levels"
sudo tailscale funnel 8000
