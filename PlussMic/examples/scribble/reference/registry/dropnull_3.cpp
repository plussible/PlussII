#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, false, true}))},
      {"b", Slot(pluss::make_series({5.0, 6.0, 7.0, 8.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.dropnull({}, true) << "\n";
  return 0;
}
