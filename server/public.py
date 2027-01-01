"""Public entry point. Keep the existing API and its SQLite database."""
import time
from fastapi import Response
from .api import app

# Global ceilings supplement the existing per-client POST limits.
_limits = {"read": 600, "register": 12, "login": 60, "publish": 20, "write": 180}
_counts = {}
@app.middleware("http")
async def public_limits(request, call_next):
    path = request.url.path
    if len(request.scope["query_string"]) > 1024 or len(path) > 160:
        return Response(status_code=414)
    if request.method == "GET":
        group = "read"
    elif request.method == "POST":
        group = {"/auth/register":"register", "/auth/login":"login"}.get(
            path, "publish" if path.startswith("/publish/") else "write")
        size = request.headers.get("content-length", "")
        if not size.isascii() or not size.isdecimal() or len(size)>7 or int(size) > (2450000 if group=="publish" or path=="/sync" or path.startswith("/finish/") else 2048):
            return Response(status_code=413)
    else:
        return Response(status_code=405)
    now = int(time.monotonic())
    minute = now // 60
    stamp, count = _counts.get(group, (minute, 0))
    if stamp != minute:
        count = 0
    if count >= _limits[group]:
        return Response(status_code=429, headers={"Retry-After":str(60-now%60)})
    _counts[group] = minute, count+1
    response = await call_next(request)
    response.headers["Cache-Control"] = "no-store"
    return response
