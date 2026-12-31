#pragma once
#include <Arduino.h>

// Never derive an API slot ID from the card position or the printer name.
struct SpoolyTarget {
  String slotId;
  String spoolId;       // empty means currently unassigned
  String printerName;
  String rawSlot;
};
struct SpoolyAssignment {
  SpoolyTarget target;
  String spoolId;       // empty for unassign
  bool confirmColor = false;
  String storageId;     // optional destination for the outgoing spool
  int storagePlace = 0; // 0 = location without a numbered position
  bool storageOnly = false; // retry storage after a confirmed slot clearance
};
