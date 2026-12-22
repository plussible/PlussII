#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0}))},
      {"b", Slot(pluss::make_series({3.0, 4.0}))},
      {"c", Slot(pluss::make_series({5.0, 6.0}))},
  });
  std::cout << data.place("a", "c", true) << "\n";
  return 0;
}
