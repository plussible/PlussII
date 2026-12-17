#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto last = data.fold([](const Stream& x) { return x.tail(1); });
  std::cout << last.to_string() << "\n";
  return 0;
}
