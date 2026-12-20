#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto more = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0}))},
  });
  pluss::kindle::RaggedPolicy policy = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Elementwise);
  policy.absent = pluss::kindle::RaggedAbsent::Null;
  std::cout << people.compare(more, policy) << "\n";
  return 0;
}
