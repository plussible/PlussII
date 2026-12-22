#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  const auto policy = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Elementwise);
  const auto carried = data.ragged(policy);
  std::cout << carried.ragged(std::nullopt).ragged().has_value() << "\n";
  return 0;
}
