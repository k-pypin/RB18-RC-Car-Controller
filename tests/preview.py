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
        if msg.data == "ARM":
            active = True
        if msg.data == "STOP":
            active = False
        if msg.data not in ("GO 0", "STATUS"):
            print(msg.data, flush=True)
        await ws.send_str("SAFE" if not active else "READY" if msg.data in ("ARM","GO 0") else "DRIVE")
    return ws


app = web.Application()
app.add_routes([web.get("/", index), web.get("/control", control)])
web.run_app(app, host="127.0.0.1", port=8178)
