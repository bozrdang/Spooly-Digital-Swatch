#include <cassert>
#include <iostream>
#include "printer_model_overrides.h"

int main() {
  using namespace printer_model_overrides;
  Store s;
  assert(s.set("printer-one", " H3C "));
  assert(s.set("printer-two", "P2S"));
  assert(s.resolve("printer-one", "") == "H3C");
  assert(s.resolve("printer-two", " ") == "P2S");
  assert(s.resolve("printer-one", "H2D") == "H2D");
  assert(s.resolve("unknown", "").empty());
  assert(effective(s, false, "printer-one", "").empty());
  assert(effective(s, true, "printer-one", "") == "H3C");
  assert(!s.set("invalid/key", "H3C"));
  assert(!s.set("printer-one", std::string(maxModelBytes+1, 'x')));
  assert(!s.set("printer-one", "H3C\nP2S"));
  assert(s.get("printer-one") == "H3C");
  std::string saved;
  assert(s.encode(saved));
  Store reloaded;
  reloaded.decode(saved);
  assert(reloaded.get("printer-one") == "H3C");
  assert(reloaded.get("printer-two") == "P2S");
  assert(reloaded.set("printer-one", ""));
  assert(reloaded.get("printer-one").empty());
  assert(reloaded.get("printer-two") == "P2S");
  assert(reloaded.encode(saved));
  reloaded.decode(saved);
  assert(reloaded.get("printer-one").empty());
  assert(reloaded.get("printer-two") == "P2S");
  reloaded.decode("{\"invalid/key\":\"H3C\",\"null-model\":null,\"printer-two\":\"P2S\"}");
  assert(reloaded.get("invalid/key").empty() && reloaded.get("null-model").empty());
  assert(reloaded.get("printer-two") == "P2S");
  reloaded.decode("broken");
  assert(reloaded.get("printer-two").empty());
  for (size_t i=0;i<maxEntries;i++) assert(reloaded.set("test-"+std::to_string(i),"H3C"));
  assert(!reloaded.set("overflow","P2S"));
  assert(reloaded.set("test-0",""));
  assert(reloaded.set("overflow","P2S"));
  std::cout << "Printer model fallback: persistence, identity isolation, precedence, clearing and bounds passed\n";
}
