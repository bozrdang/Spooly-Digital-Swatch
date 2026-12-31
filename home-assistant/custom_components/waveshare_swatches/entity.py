from homeassistant.const import CONF_HOST, EntityCategory
from homeassistant.helpers.device_registry import DeviceInfo
from homeassistant.helpers.update_coordinator import CoordinatorEntity
from .const import DOMAIN

class SwatchesEntity(CoordinatorEntity):
    _attr_has_entity_name = True
    def __init__(self, coordinator, key, name, diagnostic=False):
        super().__init__(coordinator)
        self.key = key
        self._attr_name = name
        ident = coordinator.entry.unique_id
        self._attr_unique_id = f"{ident}_{key}"
        self._attr_device_info = DeviceInfo(
            identifiers={(DOMAIN, ident)}, name=f"Waveshare {ident[-4:]}",
            manufacturer="Waveshare", model=coordinator.data["model"],
            sw_version=coordinator.data["firmware"],
            configuration_url=str(coordinator.panel.url),
        )
        if diagnostic:
            self._attr_entity_category = EntityCategory.DIAGNOSTIC
