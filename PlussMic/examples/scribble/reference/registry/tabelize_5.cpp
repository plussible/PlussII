#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  auto policy = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Rectangular);
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << data.tabelize(policy) << "\n";
  return 0;
}
