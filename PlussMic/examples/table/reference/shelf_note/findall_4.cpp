#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto samples = Shelf(pluss::make_note({"hi", "a.b", "xyz", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out1 = bad.nt().findall(".");
  } catch (const pluss::Error& e) {
    std::cout << "findall: " << e.message() << "\n";
  }
  return 0;
}
