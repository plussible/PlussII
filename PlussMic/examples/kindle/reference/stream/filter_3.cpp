#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto keep = pluss::make_series({true, true, false, false, true});
  std::cout << data.filter(keep).to_string() << "\n";
  return 0;
}
