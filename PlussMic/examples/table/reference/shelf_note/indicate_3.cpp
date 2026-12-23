#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = Shelf(pluss::make_note({"red|blue", "blue|green", "red", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  try {
    auto bad = tagged.nt().indicate("");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
