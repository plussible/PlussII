#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"a", "b", "c"}));
  const auto axis = Stream(pluss::make_timeline({"2024-03-14T09:30:00Z", "2024-12-25T00:00:00Z", "2025-01-01T12:00:00Z"}));
  std::cout << words.ts().calendar(axis) << "\n";
  return 0;
}
