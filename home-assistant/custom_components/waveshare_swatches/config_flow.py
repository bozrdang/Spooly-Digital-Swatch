"""Zeroconf discovery, with confirmation and optional web-console password."""
from __future__ import annotations
import voluptuous as vol
from homeassistant import config_entries
from homeassistant.helpers.aiohttp_client import async_get_clientsession
from homeassistant.helpers import selector
from homeassistant.const import CONF_HOST, CONF_PASSWORD
from homeassistant.helpers.service_info.zeroconf import ZeroconfServiceInfo
from .api import Panel, PanelError, PanelAuthError, normalize_id
from .const import DOMAIN

class ConfigFlow(config_entries.ConfigFlow, domain=DOMAIN):
    VERSION = 1

    async def async_step_zeroconf(self, discovery_info: ZeroconfServiceInfo):
        try:
            self.device_id = normalize_id(discovery_info.properties.get("id"))
        except PanelError:
            return self.async_abort(reason="invalid_device")
        self.host = str(discovery_info.host)
        await self.async_set_unique_id(self.device_id)
        self._abort_if_unique_id_configured(updates={CONF_HOST: self.host})
        self.context["title_placeholders"] = {"name": f"Waveshare {self.device_id[-4:]}"}
        return await self.async_step_confirm()

    async def async_step_confirm(self, user_input=None):
        errors = {}
        if user_input is not None:
            password = user_input.get(CONF_PASSWORD, "")
            try:
                status = await Panel(async_get_clientsession(self.hass), self.host, password).status()
                if status["id"] != self.device_id:
                    return self.async_abort(reason="invalid_device")
                return self.async_create_entry(
                    title=f"Waveshare {self.device_id[-4:]}",
                    data={CONF_HOST: self.host, CONF_PASSWORD: password},
                )
            except PanelAuthError:
                errors["base"] = "invalid_auth"
            except (PanelError, ValueError):
                errors["base"] = "cannot_connect"
        return self.async_show_form(step_id="confirm", data_schema=vol.Schema({
            vol.Optional(CONF_PASSWORD, default=""): selector.TextSelector(selector.TextSelectorConfig(type=selector.TextSelectorType.PASSWORD)),
        }), errors=errors)

    async def async_step_user(self, user_input=None):
        errors = {}
        if user_input is not None:
            host = user_input[CONF_HOST].strip()
            password = user_input.get(CONF_PASSWORD, "")
            try:
                status = await Panel(async_get_clientsession(self.hass), host, password).status()
                await self.async_set_unique_id(status["id"])
                self._abort_if_unique_id_configured(updates={CONF_HOST: host})
                return self.async_create_entry(title=f"Waveshare {status['id'][-4:]}",
                    data={CONF_HOST: host, CONF_PASSWORD: password})
            except PanelAuthError:
                errors["base"] = "invalid_auth"
            except (PanelError, ValueError):
                errors["base"] = "cannot_connect"
        return self.async_show_form(step_id="user", data_schema=vol.Schema({
            vol.Required(CONF_HOST): str, vol.Optional(CONF_PASSWORD, default=""): selector.TextSelector(selector.TextSelectorConfig(type=selector.TextSelectorType.PASSWORD)),
        }), errors=errors)


    async def async_step_reauth(self, entry_data):
        return await self.async_step_reauth_confirm()

    async def async_step_reauth_confirm(self, user_input=None):
        entry = self._get_reauth_entry()
        errors = {}
        if user_input is not None:
            password = user_input.get(CONF_PASSWORD, "")
            try:
                status = await Panel(async_get_clientsession(self.hass), entry.data[CONF_HOST], password).status()
                if status["id"] != entry.unique_id:
                    return self.async_abort(reason="invalid_device")
                return self.async_update_reload_and_abort(entry, data_updates={CONF_PASSWORD: password})
            except PanelAuthError:
                errors["base"] = "invalid_auth"
            except (PanelError, ValueError):
                errors["base"] = "cannot_connect"
        return self.async_show_form(step_id="reauth_confirm", data_schema=vol.Schema({
            vol.Optional(CONF_PASSWORD, default=""): selector.TextSelector(selector.TextSelectorConfig(type=selector.TextSelectorType.PASSWORD)),
        }), errors=errors)
