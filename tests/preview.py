"""Local browser preview. No hardware or radio access. Requires aiohttp."""
from pathlib import Path
from aiohttp import web
import time

async def index(request):
    return web.FileResponse(Path(__file__).resolve().parents[1] / "phone/main/index.html")


async def control(request):
    ws = web.WebSocketResponse()
    await ws.prepare(request)
    active = False
    last = 0
    async for msg in ws:
        if msg.type != web.WSMsgType.TEXT:
            break
        if time.monotonic() - last > .2:
            active = False
        last = time.monotonic()
        if msg.data in ("ARM", "ARM 0", "ARM 1", "ARM 2", "ARM 3"):
            active = True
        if msg.data == "STOP":
            active = False
        if msg.data not in ("GO 0", "STATUS"):
            print(msg.data, flush=True)
        await ws.send_str("SAFE" if not active else "READY" if msg.data.startswith("ARM") or msg.data == "GO 0" else "DRIVE")
    return ws


async def stats(request):
    return web.json_response(dict(high=0, low=0, errors=0))


app = web.Application()
app.add_routes([web.get("/", index), web.get("/stats", stats), web.get("/control", control)])
web.run_app(app, host="127.0.0.1", port=8178)
