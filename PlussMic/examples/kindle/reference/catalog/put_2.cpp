#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  const auto low = data.keys("score").lt(2.0);
  const auto fresh = Stream(pluss::make_series({-1.0, -2.0, -3.0, -4.0, -5.0}));
  std::cout << data.put(low, fresh) << "\n";
  return 0;
}
