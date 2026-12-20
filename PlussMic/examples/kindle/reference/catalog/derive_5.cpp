#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"w", Stream(pluss::make_series({10.0, 20.0}))},
  });
  auto policy = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Elementwise);
  policy.absent = pluss::kindle::RaggedAbsent::Null;
  std::cout << data.derive("v", "w", "+", "sum", policy) << "\n";
  return 0;
}
