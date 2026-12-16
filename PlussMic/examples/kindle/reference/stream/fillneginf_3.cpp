#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0}));
  const auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  std::cout << data.fillneginf(0.0).to_string() << "\n";
  std::cout << words.fillneginf(0.0).to_string() << "\n";
  return 0;
}
