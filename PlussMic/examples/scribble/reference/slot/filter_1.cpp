#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto keep = pluss::make_series({true, false, true, false, true});
  std::cout << data.filter(keep) << "\n";
  return 0;
}
