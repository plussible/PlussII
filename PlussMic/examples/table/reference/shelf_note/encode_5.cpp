#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto payloads = Shelf(pluss::make_note({"Accra Mall", "50% off!", "path/to/file", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out1 = bad.nt().encode();
  } catch (const pluss::Error& e) {
    std::cout << "encode: " << e.message() << "\n";
  }
  return 0;
}
