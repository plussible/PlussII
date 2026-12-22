#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto more = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0}))},
  });
  pluss::kindle::RaggedPolicy policy = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Elementwise);
  policy.absent = pluss::kindle::RaggedAbsent::Null;
  std::cout << people.compare(more, policy) << "\n";
  return 0;
}
