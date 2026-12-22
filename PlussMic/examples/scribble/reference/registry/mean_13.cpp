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
  options.ragged->domain = pluss::mic::Policy::Domain::Exact;
  try {
    std::cout << data.mean(options) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mean: " << e.message() << "\n";
  }
  return 0;
}
