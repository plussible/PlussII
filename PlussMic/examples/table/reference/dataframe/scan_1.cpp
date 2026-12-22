#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Bola", "Chen", "Dede"}))},
      {"score",   Shelf(pluss::make_series({10.0, 20.0, 0.0, 5.0}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  std::cout << scores; std::cout << "\n";
  auto running_max = scores.scan(ScanStatistic::Maximum);  // skip_nulls = true (default)
  std::cout << running_max; std::cout << "\n";
  return 0;
}
