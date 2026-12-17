#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({true, false}), pluss::make_series({true, false}));
  const auto full = Stream(pluss::make_series({true, false, true}));
  std::cout << "no gaps: " << full.any(false).to_int() << "\n";
  try {
    std::cout << "any: " << gaps.any(false).to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "with a gap: " << e.message() << "\n";
  }
  return 0;
}
