#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({1.0, 2.0, 9.0, 2.0, 1.0, 7.0}), pluss::make_series({true, true, true, true, true, false}));
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  std::cout << "with gaps: " << gaps.kurtosis().to_dbl() << "\n";
  try {
    std::cout << "kurtosis: " << words.kurtosis().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
