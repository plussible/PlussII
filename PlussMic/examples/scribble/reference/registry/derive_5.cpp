#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"w", Slot(pluss::make_series({10.0, 20.0}))},
  });
  auto policy = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Elementwise);
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << data.derive("v", "w", "+", "sum", policy) << "\n";
  return 0;
}
