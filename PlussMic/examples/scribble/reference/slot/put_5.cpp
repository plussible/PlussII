#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto mask = pluss::table::Shelf(pluss::make_series({true}));
  try {
    std::cout << data.put(mask, 0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "put: " << e.message() << "\n";
  }
  return 0;
}
