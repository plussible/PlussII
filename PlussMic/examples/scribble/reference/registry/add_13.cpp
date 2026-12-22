#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto other = Registry({
      {"score", Slot(pluss::make_series({1.0, 1.0, 1.0}))},
      {"visits", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  pluss::mic::Policy::Ragged policy;
  policy.absent = pluss::mic::Policy::Absent::Fill;
  policy.fill = pluss::mic::FillValue(0.0);
  policy.fills.emplace("visits", pluss::mic::FillValue(100.0));
  std::cout << data.add(other, policy) << "\n";
  return 0;
}
