#include <pluss/pluss.h>

#include <cstdint>
#include <iostream>
#include <vector>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  const std::vector<std::int64_t> positions{2, 0};
  std::cout << data.take(positions) << "\n";
  return 0;
}
