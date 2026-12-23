#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto logs = DataFrame({
      {"logs", Shelf(pluss::make_note(
          {"ERROR: disk full", "warning: low memory", "INFO: restart ok", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto out1 = bad.nt().has("ERROR");
  } catch (const pluss::Error& e) {
    std::cout << "has: " << e.message() << "\n";
  }
  return 0;
}
