import hashlib
import json
import os
from http.client import HTTPConnection
from pathlib import Path


class Fault(Exception):
    pass


def require(cond, key):
    if not cond:
        raise Fault(key)


def hashof(b):
    return hashlib.sha256(b if isinstance(b, bytes) else b.encode()).hexdigest()


def dump(p, x):
    p.write_text(json.dumps(x, indent=2))


class Service:
    def __init__(self, port):
        require(1024 <= port <= 65535 and port not in (8787, 8830), "service_port")
        self.port = port
        self.token = Path(os.environ["SERVICE_TOKEN_FILE"]).read_text().strip()

    def req(self, endpoint, data=None, method=None, binary=False, timeout=90):
        c = HTTPConnection("localhost", self.port, timeout=timeout)
        headers = {
            "Authorization": "Bearer " + self.token,
            "Accept": "application/json",
        }
        body = None
        if data is not None:
            if isinstance(data, bytes):
                body = data
                headers.update(
                    {
                        "Content-Type": "application/octet-stream",
                        "X-Artifact-Name": "official-uiflow.bin",
                    }
                )
            else:
                body = json.dumps(data).encode()
                headers["Content-Type"] = "application/json"
        try:
            c.request(
                method or ("POST" if data is not None else "GET"),
                "/api/v1/" + endpoint,
                body,
                headers,
            )
            r = c.getresponse()
            b = r.read()
            if r.status < 200 or r.status >= 300:
                try:
                    error = json.loads(b)["error"]["code"]
                except (ValueError, TypeError, KeyError):
                    error = "unknown"
                raise Fault(f"http_{r.status}_{error}")
            return b if binary else json.loads(b)
        finally:
            c.close()
