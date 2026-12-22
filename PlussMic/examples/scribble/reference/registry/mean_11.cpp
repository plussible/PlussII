#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  pluss::scribble::RegistryReduceOptions options;
  options.axis = pluss::scribble::Axis::Field;
  options.ragged = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Reduce);
  options.ragged->absent = pluss::mic::Policy::Absent::Null;
  options.ragged->nulls = pluss::mic::Policy::Nulls::Propagate;
  std::cout << data.mean(options) << "\n";
  return 0;
}
