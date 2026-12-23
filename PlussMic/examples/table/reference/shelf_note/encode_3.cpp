#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = Shelf(pluss::make_note({"Accra Mall", "50% off!", "path/to/file", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  try {
    auto bad = payloads.nt().encode("base32");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
