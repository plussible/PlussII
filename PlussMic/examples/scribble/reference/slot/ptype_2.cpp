#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << data.ptype() << "\n";
  const auto spans = Slot(pluss::duration::nanos({5}, {1}));
  std::cout << spans.ptype() << "\n";
  return 0;
}
