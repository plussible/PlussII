#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto more = Slot(pluss::make_series({9.0, 2.0}));
  const auto joined = data.concat(more);
  std::cout << data.size() << " " << more.size() << " " << joined.size() << "\n";
  return 0;
}
