from homeassistant.components.switch import SwitchEntity
from .entity import SwatchesEntity
from .const import DOMAIN

async def async_setup_entry(hass, entry, async_add_entities):
    async_add_entities([Display(hass.data[DOMAIN][entry.entry_id])])

class Display(SwatchesEntity, SwitchEntity):
    _attr_icon = "mdi:monitor"
    def __init__(self, coordinator):
        super().__init__(coordinator, "display", "Display")
    @property
    def is_on(self):
        return self.coordinator.data["on"]
    async def async_turn_on(self, **kwargs):
        await self.coordinator.set_display(True)
    async def async_turn_off(self, **kwargs):
        await self.coordinator.set_display(False)
