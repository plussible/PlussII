#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << data.tl().year().to_string() << "\n";
  std::cout << data.tl().month().to_string() << "\n";
  return 0;
}
