#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))},
  });
  const auto low = data.keys("score").lt(2.0);
  data.put_("score", low, Stream(pluss::make_series({7.0, 7.0, 7.0})));
  std::cout << data << "\n";
  return 0;
}
