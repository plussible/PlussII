#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_series({1.0, 2.0}))}}),
      Registry({{"a", Slot(pluss::make_series({1.0, 2.0}))}, {"b", Slot(pluss::make_series({3.0, 4.0}))}}),
  });
  try {
    std::cout << data.nfields() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nfields: " << e.message() << "\n";
  }
  return 0;
}
