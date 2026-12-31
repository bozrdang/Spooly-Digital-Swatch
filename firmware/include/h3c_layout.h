#pragma once

// The HA snapshot uses 33-1 ... 33-9 for the nine H3C positions.
// Keep their source identifiers for data lookup; translate only presentation.
namespace h3c_layout {
constexpr int kSlotCount = 9;
constexpr int kBackCount = 4;
constexpr int kFrontCount = 5;

inline int slotNumber(const char *label) {
  if (!label || label[0] != '3' || label[1] != '3' || label[2] != '-' ||
      label[3] < '1' || label[3] > '9' || label[4] != '\0') return 0;
  return label[3] - '0';
}

constexpr int rowSlot(int row, int index) {
  return row == 0 ? 2 * (index + 1) : 2 * index + 1;
}

struct SlotRef {
  int unit = -1;
  int index = -1;
};

struct Mapping {
  SlotRef slots[kSlotCount];
  unsigned seen = 0;
  bool valid = true;

  void add(const char *label, int unit, int index) {
    int number = slotNumber(label);
    if (!number || (seen & (1u << (number - 1)))) {
      valid = false;
      return;
    }
    seen |= 1u << (number - 1);
    slots[number - 1] = {unit, index};
  }

  bool complete() const { return valid && seen == (1u << kSlotCount) - 1; }
};
}
