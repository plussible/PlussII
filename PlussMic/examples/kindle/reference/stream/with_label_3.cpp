#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0}));
  std::cout << data.with_label(pluss::table::Shelf(pluss::series::arange(100, 102, pluss::ScalarType::Int64))).to_string() << "\n";
  return 0;
}
