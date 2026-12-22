#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0}))},
      {"b", Slot(pluss::make_series({2.0}))},
  });
  std::cout << std::boolalpha << data.contains_all({"a", "z"}) << "\n";
  return 0;
}
