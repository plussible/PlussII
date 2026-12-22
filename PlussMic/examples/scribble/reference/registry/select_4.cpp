#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto low = Registry({{"score", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}, {"visits", Slot(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}});
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto flags = pluss::table::Shelf(pluss::make_series({true, false}));
  try {
    std::cout << Registry::select({flags}, {low}, data) << "\
  ";
  } catch (const pluss::Error& e) {
    std::cout << "select: " << e.message() << "\n";
  }
  return 0;
}
