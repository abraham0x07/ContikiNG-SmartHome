"""Flask dashboard with explicit device requests and event-only background polling."""
import asyncio
import json
import queue
import threading
import time
from pathlib import Path

from flask import Flask, Response, jsonify, render_template, request, stream_with_context

from coap_client import CoAPClient, CoAPError
from event_manager import EventManager

BASE = Path(__file__).resolve().parent
CONFIG = json.loads((BASE / "devices.json").read_text())
app = Flask(__name__, template_folder="../web/templates", static_folder="../web/static")

_loop = asyncio.new_event_loop()
_client = CoAPClient()
_events = EventManager(_client, CONFIG.get("event_poll_seconds", 1.0))
_ready = threading.Event()
_subscribers = set()


def _broadcast(event):
    for q in tuple(_subscribers):
        try:
            q.put_nowait(event)
        except queue.Full:
            pass


_events.add_listener(_broadcast)


def _worker():
    asyncio.set_event_loop(_loop)
    async def boot():
        await _client.start()
        _events.start()
    _loop.run_until_complete(boot())
    _ready.set()
    _loop.run_forever()


threading.Thread(target=_worker, daemon=True, name="coap-event-loop").start()
_ready.wait(timeout=5)


def run_async(coro, timeout=8):
    if not _ready.is_set():
        raise CoAPError("CoAP worker did not start")
    future = asyncio.run_coroutine_threadsafe(coro, _loop)
    return future.result(timeout=timeout)


def failure(exc, status=502):
    return jsonify({"ok": False, "error": str(exc)}), status


@app.get("/")
def index():
    return render_template("index.html")


@app.get("/api/temperature")
def temperature():
    try:
        return jsonify({"ok": True, "data": run_async(_client.get("temperature", "temperature"))})
    except Exception as exc:
        return failure(exc)


@app.get("/api/<device>")
def get_device(device):
    if device not in CONFIG["devices"]:
        return failure("Unknown device", 404)
    try:
        return jsonify({"ok": True, "data": run_async(_client.get(device, device))})
    except Exception as exc:
        return failure(exc)


@app.put("/api/<device>")
def put_device(device):
    if device not in ("lamp", "door", "fan"):
        return failure("This device cannot be controlled", 404)
    data = request.get_json(silent=True)
    if not isinstance(data, dict):
        return failure("Expected a JSON object", 400)
    if device == "lamp" and data.get("state") not in ("ON", "OFF"):
        return failure("state must be ON or OFF", 400)
    if device == "door" and data.get("state") not in ("OPEN", "CLOSED"):
        return failure("state must be OPEN or CLOSED", 400)
    if device == "fan":
        rpm = data.get("rpm")
        if isinstance(rpm, bool) or not isinstance(rpm, int) or not 0 <= rpm <= 100:
            return failure("rpm must be an integer from 0 to 100", 400)
    try:
        result = run_async(_client.put(device, data, device))
        return jsonify({"ok": True, "data": result})
    except Exception as exc:
        return failure(exc)


@app.put("/api/pir/trigger")
def trigger_pir():
    data = request.get_json(silent=True)
    if not isinstance(data, dict) or not isinstance(data.get("motion"), bool):
        return failure("Expected {\"motion\": true|false}", 400)
    try:
        result = run_async(_client.put("pir", data, "pir/trigger"))
        return jsonify({"ok": True, "data": result})
    except Exception as exc:
        return failure(exc)


@app.get("/api/events")
def events():
    return jsonify({"ok": True, "events": _events.snapshot()})


@app.get("/api/stream")
def stream():
    q = queue.Queue(maxsize=50)
    _subscribers.add(q)
    @stream_with_context
    def generate():
        try:
            yield "event: ready\ndata: {}\n\n"
            while True:
                try:
                    item = q.get(timeout=15)
                    yield f"event: security\ndata: {json.dumps(item)}\n\n"
                except queue.Empty:
                    yield ": keepalive\n\n"
        finally:
            _subscribers.discard(q)
    return Response(generate(), mimetype="text/event-stream",
                    headers={"Cache-Control": "no-cache", "X-Accel-Buffering": "no"})


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000, threaded=True)
