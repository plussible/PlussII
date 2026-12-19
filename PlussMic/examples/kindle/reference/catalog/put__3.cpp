#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))},
  });
  const auto low = data.keys("score").lt(2.0);
  std::cout << data.put_("score", low, 0.0).put_("score", data.keys("score").ge(2.0), 9.0) << "\n";
  return 0;
}
