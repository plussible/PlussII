#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto axis = Stream(pluss::make_timeline({"2024-02-29T23:59:59Z", "2023-12-31T00:00:00Z"}));
  std::cout << axis.ts().calendar(axis) << "\n";
  return 0;
}
