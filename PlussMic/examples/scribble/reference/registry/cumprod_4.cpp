#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"b", Slot(pluss::make_series({2.0, 2.0}))},
  });
  std::cout << data.cumprod() << "\n";
  return 0;
}
