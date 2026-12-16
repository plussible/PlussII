#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}));
  const auto words = Slot(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  std::cout << data.fillposinf(0.0).tabelize().to_string() << "\n";
  std::cout << words.fillposinf(0.0).tabelize().to_string() << "\n";
  return 0;
}
