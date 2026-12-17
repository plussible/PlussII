#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto twice = [](const Stream& all) { return all.mul(2.0); };
  std::cout << data.transform(twice).to_string() << "\n";
  return 0;
}
