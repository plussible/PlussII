#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  const auto more = Stream(pluss::make_series({9.0, 2.0}));
  std::cout << data.append(more).to_string() << "\n";
  return 0;
}
