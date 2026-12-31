#pragma once
#include "services/pn532_hsu.h"
// UI-loop only. Scan on demand; not at boot or during normal dashboard use.
namespace nfc_reader {
bool start();
void poll();
void cancel();
pn532::ScanState state();
const char *uid();
const char *status();
}
