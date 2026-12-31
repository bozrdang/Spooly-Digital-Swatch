"""Home Assistant local integration."""
from datetime import timedelta
import logging
from homeassistant.const import CONF_HOST, CONF_PASSWORD
from homeassistant.exceptions import ConfigEntryAuthFailed, HomeAssistantError
from homeassistant.helpers.aiohttp_client import async_get_clientsession
from homeassistant.helpers.update_coordinator import DataUpdateCoordinator, UpdateFailed
from .api import Panel, PanelError, PanelAuthError
from .const import DOMAIN, PLATFORMS

_LOGGER = logging.getLogger(__name__)

class PanelCoordinator(DataUpdateCoordinator):
    def __init__(self, hass, entry):
        super().__init__(hass, _LOGGER, name=DOMAIN, update_interval=timedelta(seconds=15), config_entry=entry)
        self.entry = entry
        self.panel = Panel(async_get_clientsession(hass), entry.data[CONF_HOST], entry.data.get(CONF_PASSWORD, ""))
    async def _async_update_data(self):
        try:
            data = await self.panel.status()
            if data["id"] != self.entry.unique_id:
                raise PanelError("IP address belongs to another device")
            return data
        except PanelAuthError as err:
            raise ConfigEntryAuthFailed(str(err)) from err
        except PanelError as err:
            raise UpdateFailed(str(err)) from err
    async def set_display(self, value):
        try:
            # Check identity before a mutation if the address has been reused.
            data = await self.panel.status()
            if data["id"] != self.entry.unique_id:
                raise PanelError("IP address belongs to another device")
            await self.panel.set_on(value)
            self.async_set_updated_data({**data, "on": value})
        except PanelError as err:
            await self.async_request_refresh()
            raise HomeAssistantError(str(err)) from err

async def async_setup_entry(hass, entry):
    coordinator = PanelCoordinator(hass, entry)
    await coordinator.async_config_entry_first_refresh()
    hass.data.setdefault(DOMAIN, {})[entry.entry_id] = coordinator
    await hass.config_entries.async_forward_entry_setups(entry, PLATFORMS)
    entry.async_on_unload(entry.add_update_listener(_reload))
    return True

async def _reload(hass, entry):
    await hass.config_entries.async_reload(entry.entry_id)

async def async_unload_entry(hass, entry):
    if await hass.config_entries.async_unload_platforms(entry, PLATFORMS):
        hass.data[DOMAIN].pop(entry.entry_id)
        return True
    return False
