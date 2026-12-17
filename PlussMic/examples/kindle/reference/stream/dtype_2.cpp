#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.dtype() << "\n";
  const auto days = Stream(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << days.dtype() << "\n";
  return 0;
}
