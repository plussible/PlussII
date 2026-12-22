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
      {"score", Slot(pluss::make_series({1.0, 1.0, 1.0, 1.0}))},
      {"visits", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  pluss::mic::Policy::Ragged policy;
  policy.alignment = pluss::mic::Policy::Matching::Label;
  try {
    std::cout << data.add(other, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "add: " << e.message() << "\n";
  }
  return 0;
}
