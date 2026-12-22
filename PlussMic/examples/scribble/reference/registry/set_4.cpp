#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.set({"a", "b"}) = {Slot(pluss::make_series({1.0, 2.0})), Slot(pluss::make_series({3.0, 4.0}))};
  std::cout << data << "\n";
  return 0;
}
