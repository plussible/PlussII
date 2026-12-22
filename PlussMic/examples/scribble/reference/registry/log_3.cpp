#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.718281828459045, 10.0, 100.0}))},
      {"b", Slot(pluss::make_series({100.0, 10.0, 2.718281828459045, 1.0}))},
  });
  std::cout << data.log() << "\n";
  return 0;
}
