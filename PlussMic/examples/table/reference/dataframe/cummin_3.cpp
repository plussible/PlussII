#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen", "Dede"})},
      {"score",   Shelf(pluss::make_series({10.0, 20.0, 0.0, 5.0}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  DataFrame bad;
  try {
    auto running_min_strict = bad.cummin(false);
  } catch (const pluss::Error& e) {
    std::cout << "cummin: " << e.message() << "\n";
  }
  return 0;
}
