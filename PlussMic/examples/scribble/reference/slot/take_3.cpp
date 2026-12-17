#include <pluss/pluss.h>

#include <cstdint>
#include <iostream>
#include <vector>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const std::vector<std::int64_t> positions{1, 2};
  std::cout << data.take(positions) << "\n";
  return 0;
}
