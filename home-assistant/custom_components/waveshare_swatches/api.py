"""Local HTTP client. No Spooly credentials are needed or requested."""
from aiohttp import BasicAuth, ClientError, ClientTimeout
from yarl import URL

class PanelError(Exception):
    pass

class PanelAuthError(PanelError):
    pass

def normalize_id(value):
    value = str(value).replace(":", "").replace("-", "").lower()
    if len(value) != 12 or any(c not in "0123456789abcdef" for c in value):
        raise PanelError("Invalid panel identity")
    return value

class Panel:
    def __init__(self, session, host, password=""):
        self.session = session
        self.url = URL.build(scheme="http", host=host, port=80)
        self.auth = BasicAuth("admin", password) if password else None

    async def request(self, method, path, body=None):
        try:
            async with self.session.request(
                method, self.url.with_path(path), json=body,
                auth=self.auth, timeout=ClientTimeout(total=8),
                allow_redirects=False,
            ) as response:
                if response.status in (401, 403):
                    raise PanelAuthError("Panel password required")
                if response.status != 200:
                    raise PanelError(f"HTTP {response.status}")
                data = await response.json()
        except (ClientError, ValueError, TimeoutError) as err:
            raise PanelError("Panel unreachable or invalid response") from err
        if not isinstance(data, dict):
            raise PanelError("Invalid response")
        return data

    async def status(self):
        data = await self.request("GET", "/api/status")
        data["id"] = normalize_id(data.get("id"))
        if (type(data.get("on")) is not bool or type(data.get("spooly_connected")) is not bool
            or type(data.get("rssi")) is not int or type(data.get("uptime")) is not int
            or data["uptime"] < 0 or not isinstance(data.get("model"), str)
            or not isinstance(data.get("firmware"), str)):
            raise PanelError("Unexpected status fields")
        return data

    async def set_on(self, value):
        data = await self.request("POST", "/api/display", {"on": value})
        if data.get("on") is not value:
            raise PanelError("Display did not confirm requested state")
        return value
