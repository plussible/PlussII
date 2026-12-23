#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_note({"red|blue", "blue|green", "red", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out1 = bad.nt().indicate();
  } catch (const pluss::Error& e) {
    std::cout << "indicate: " << e.message() << "\n";
  }
  return 0;
}
