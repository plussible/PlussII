#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N"}))},
      {"q", Stream(pluss::make_note({"q1", "q1"}))},
      {"amt", Stream(pluss::make_series({1.0, 2.0}))},
  });
  try {
    std::cout << sales.pivot("region", "q", "amt") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot: " << e.message() << "\n";
  }
  return 0;
}
