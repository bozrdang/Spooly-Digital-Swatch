from homeassistant.components.sensor import SensorEntity, SensorDeviceClass, SensorStateClass
from .entity import SwatchesEntity
from .const import DOMAIN

async def async_setup_entry(hass, entry, async_add_entities):
    c = hass.data[DOMAIN][entry.entry_id]
    async_add_entities([
        Diagnostic(c, "rssi", "Wi-Fi signal", "dBm", SensorDeviceClass.SIGNAL_STRENGTH, SensorStateClass.MEASUREMENT),
        Diagnostic(c, "firmware", "Firmware version"),
        Diagnostic(c, "uptime", "Uptime", "s", SensorDeviceClass.DURATION),
    ])

class Diagnostic(SwatchesEntity, SensorEntity):
    def __init__(self, c, key, name, unit=None, device_class=None, state_class=None):
        super().__init__(c, key, name, True)
        self._attr_native_unit_of_measurement = unit
        self._attr_device_class = device_class
        self._attr_state_class = state_class
    @property
    def native_value(self):
        return self.coordinator.data[self.key]
