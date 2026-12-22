#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"a", "b", "c", "d", "e"}))},
      {"x", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"y", Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
  });
  std::cout << data.corr() << "\n";
  return 0;
}
