#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}), pluss::make_series({true, true, false}))}}),
  });
  pluss::table::DataFrame::DropOptions options;
  options.features = {"score", "visits"};
  options.threshold = 2;
  std::cout << data.dropnull(options).frame(0) << "\n";
  return 0;
}
