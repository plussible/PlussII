#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({pluss::make_timeline({"2025-06-15"}), "fig"});
  std::cout << data.tl(pluss::scribble::Policy::timeline_only).year() << "\n";
  return 0;
}
