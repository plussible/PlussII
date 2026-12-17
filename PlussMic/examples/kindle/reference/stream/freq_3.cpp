#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.freq().to_string() << "\n";
  pluss::kindle::FreqOptions options;
  options.dropnull = false;
  std::cout << data.freq(options).to_string() << "\n";
  return 0;
}
