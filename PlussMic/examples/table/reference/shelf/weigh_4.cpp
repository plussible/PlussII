#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out3 = bad.weigh({1.0, 2.0, 3.0}, WindowStatistic::Sum);
  } catch (const pluss::Error& e) {
    std::cout << "weigh: " << e.message() << "\n";
  }
  return 0;
}
