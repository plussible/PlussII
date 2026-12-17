#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto first = data.fold([](const Stream& x) { return x.head(1); }, pluss::table::ResultShape::Reduce);
  std::cout << first.to_string() << "\n";
  return 0;
}
