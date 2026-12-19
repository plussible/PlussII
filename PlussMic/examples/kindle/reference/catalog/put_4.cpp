#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  const auto flags = Stream(pluss::make_series({true, false, true, false, true}));
  std::cout << data.put(flags, 0.0) << "\n";
  return 0;
}
