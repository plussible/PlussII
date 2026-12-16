#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto a = Stream(pluss::make_series({true, false, true, false}));
  const auto shorter = Stream(pluss::make_series({true, false}));
  try {
    std::cout << a.land(shorter).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "land: " << e.message() << "\n";
  }
  return 0;
}
