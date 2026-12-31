"""Event-only polling: no ordinary device or sensor state is polled."""
import asyncio
import time
from collections import deque

class EventManager:
    def __init__(self, client, interval=1.0, max_events=100):
        self.client = client
        self.interval = max(0.25, float(interval))
        self.events = deque(maxlen=max_events)
        self._task = None
        self._running = False
        self._listeners = set()

    def add_listener(self, callback): self._listeners.add(callback)
    def snapshot(self): return list(self.events)

    async def _poll_once(self):
        devices = ("pir", "lamp", "door", "fan", "temperature")
        results = await asyncio.gather(*(self.client.get(name, "events") for name in devices), return_exceptions=True)
        for device, data in zip(devices, results):
            if isinstance(data, Exception): continue
            for event in data.get("events", []):
                record = {"device": device, "type": event.get("type", "security"),
                          "message": event.get("message", f"Event from {device}"),
                          "timestamp": time.time(), "mote_uptime": event.get("timestamp")}
                self.events.appendleft(record)
                for listener in tuple(self._listeners):
                    result = listener(record)
                    if asyncio.iscoroutine(result): await result

    async def _run(self):
        while self._running:
            await self._poll_once()
            await asyncio.sleep(self.interval)

    def start(self):
        if not self._running:
            self._running = True
            self._task = asyncio.create_task(self._run())

    async def stop(self):
        self._running = False
        if self._task:
            self._task.cancel()
            try: await self._task
            except asyncio.CancelledError: pass
