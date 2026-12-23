#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note({"A", "BB", "CCCC", ""}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto left = bad.nt().pad(6, TextAlign::Left, '.');
  } catch (const pluss::Error& e) {
    std::cout << "pad: " << e.message() << "\n";
  }
  return 0;
}
