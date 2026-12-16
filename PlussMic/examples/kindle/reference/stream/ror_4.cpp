#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto a = Stream(pluss::make_series({true, false, true, false}));
  const auto shorter = Stream(pluss::make_series({true, false}));
  try {
    std::cout << a.ror(shorter).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ror: " << e.message() << "\n";
  }
  return 0;
}
