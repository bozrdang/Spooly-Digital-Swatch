from homeassistant.components.binary_sensor import BinarySensorEntity, BinarySensorDeviceClass
from .entity import SwatchesEntity
from .const import DOMAIN

async def async_setup_entry(hass, entry, async_add_entities):
    c = hass.data[DOMAIN][entry.entry_id]
    async_add_entities([Online(c), Spooly(c)])

class Online(SwatchesEntity, BinarySensorEntity):
    _attr_device_class = BinarySensorDeviceClass.CONNECTIVITY
    def __init__(self, c):
        super().__init__(c, "online", "Online", True)
    @property
    def available(self):
        return True
    @property
    def is_on(self):
        return self.coordinator.last_update_success

class Spooly(SwatchesEntity, BinarySensorEntity):
    _attr_device_class = BinarySensorDeviceClass.CONNECTIVITY
    def __init__(self, c):
        super().__init__(c, "spooly_connected", "Spooly connected", True)
    @property
    def is_on(self):
        return self.coordinator.data["spooly_connected"]
