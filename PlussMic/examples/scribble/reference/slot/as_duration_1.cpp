#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::duration::nanos({1000000000, 60000000000}, {2}));
  std::cout << data.as_duration() << "\n";
  return 0;
}
