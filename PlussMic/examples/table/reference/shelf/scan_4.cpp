#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  Shelf bad;
  try {
    auto out2 = bad.scan(ScanStatistic::Sum, false);
  } catch (const pluss::Error& e) {
    std::cout << "scan: " << e.message() << "\n";
  }
  return 0;
}
