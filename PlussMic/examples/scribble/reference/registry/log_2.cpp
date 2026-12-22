#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 2.718281828459045, 10.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.log() << "\n";
  return 0;
}
