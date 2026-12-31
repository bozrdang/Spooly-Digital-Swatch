#pragma once

#include <Arduino.h>

// Polls FilaMan's Display API (GET /api/v1/display/printers/{id}, schema v3),
// maps it onto the panel's page layout and feeds the same
// ui_update_* callbacks as MQTT. Active when FilamanClient is configured.

void display_poll_begin();
// During a scroll, postpone routine reads/UI snapshot application, not explicit assignment writes.
void display_poll_loop(bool deferBackground = false);
bool display_poll_active();
// True after repeated Display API failures. The panel keeps polling and also
// accepts MQTT until the next successful snapshot.
bool display_poll_needs_mqtt();
// Printer picker selection (FilaMan printer id as decimal string).
void display_poll_set_printer(const String &filamanPrinterId);
String display_poll_active_printer();
// Short reason the board is or isn't updating. Safe to show on the config page.
const char *display_poll_status();
uint32_t display_poll_last_latency_ms();
// Only allow display DMA recovery when no Spooly network work is in flight.
bool display_poll_safe_rgb_resync();
bool display_poll_network_idle();

// All Spooly operations share the polling worker and its TLS/cache state.
#include "spooly_assignment.h"
bool display_poll_assignment_inventory();
bool display_poll_assignment_locations();
bool display_poll_assignment_tag(const String &uid,uint32_t token);
bool display_poll_assignment_write(const SpoolyAssignment &change);

bool display_poll_spooly_connected();
