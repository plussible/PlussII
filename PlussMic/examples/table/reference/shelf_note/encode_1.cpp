#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto payloads = Shelf(pluss::make_note({"Accra Mall", "50% off!", "path/to/file", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out1 = payloads.nt().encode();
  std::cout << out1; std::cout << "\n";
  return 0;
}
