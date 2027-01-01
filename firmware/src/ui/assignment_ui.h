#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include "models.h"
#include "filaman_client.h"

void assignment_ui_open(const String &printerName,const String &visibleLabel,const OverviewSlot &slot,const String &displayName=String());
bool assignment_ui_visible();
void assignment_ui_inventory_result(const FmResult &result,JsonDocument &inventory);
void assignment_ui_locations_result(const FmResult &result,JsonDocument &locations);
void assignment_ui_write_result(const FmResult &result);

void assignment_ui_loop();
void assignment_ui_tag_result(uint32_t token,const FmResult &result,JsonDocument &spool);
