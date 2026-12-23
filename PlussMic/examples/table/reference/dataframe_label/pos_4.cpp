#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}},
      Shelf(pluss::make_series({10.0, 20.0, 10.0, 30.0})));
  DataFrame bad;
  try {
    auto out = bad.labels().pos(10.0);
  } catch (const pluss::Error& e) {
    std::cout << "pos: " << e.message() << "\n";
  }
  return 0;
}
