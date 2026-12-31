"""Request/response CoAP client. All mote addresses come from devices.json."""
import asyncio
import json
import socket
from pathlib import Path
from urllib.parse import quote

import aiocoap
import aiocoap.resource

CONFIG_PATH = Path(__file__).with_name("devices.json")


class CoAPError(RuntimeError):
    pass


class CoAPClient:
    def __init__(self, config_path=CONFIG_PATH):
        self.config_path = Path(config_path)
        self.config = json.loads(self.config_path.read_text())
        self.devices = self.config["devices"]
        self.timeout = float(self.config.get("request_timeout_seconds", 3.0))
        self._context = None
        self._lock = asyncio.Lock()

    async def start(self):
        # aiocoap uses the OS IPv6 routing table. The route for the mote prefix
        # must point to tun0; binding to tun0 is not portable across aiocoap versions.
        if self._context is None:
            async with self._lock:
                if self._context is None:
                    self._context = await aiocoap.Context.create_client_context()

    def _uri(self, device, resource):
        if device not in self.devices:
            raise CoAPError(f"Unknown device: {device}")
        item = self.devices[device]
        return f"coap://[{item['ip']}]:{int(item.get('port', 5683))}/{quote(resource)}"

    async def request(self, device, method, resource, payload=None):
        interface = self.config.get("interface", "tun0")
        try:
            socket.if_nametoindex(interface)
        except OSError as exc:
            raise CoAPError(f"IPv6 tunnel interface {interface!r} is unavailable; start tunslip6 first") from exc
        await self.start()
        code = {"GET": aiocoap.GET, "PUT": aiocoap.PUT}.get(method.upper())
        if code is None:
            raise CoAPError(f"Unsupported CoAP method: {method}")
        body = b"" if payload is None else json.dumps(payload).encode("utf-8")
        request = aiocoap.Message(code=code, uri=self._uri(device, resource), payload=body)
        try:
            response = await asyncio.wait_for(self._context.request(request).response, self.timeout)
            raw = response.payload.decode("utf-8", errors="replace")
            if not response.code.is_successful():
                raise CoAPError(f"{device}: CoAP returned {response.code}; {raw}")
            if not raw:
                return {"ok": True}
            try:
                return json.loads(raw)
            except json.JSONDecodeError:
                return {"raw": raw}
        except asyncio.TimeoutError as exc:
            raise CoAPError(f"{device} timed out after {self.timeout:g}s") from exc
        except OSError as exc:
            raise CoAPError(f"{device} network error: {exc}") from exc

    async def close(self):
        if self._context is not None:
            await self._context.shutdown()
            self._context = None

    async def get(self, device, resource=None):
        return await self.request(device, "GET", resource or device)

    async def put(self, device, payload, resource=None):
        return await self.request(device, "PUT", resource or device, payload)
