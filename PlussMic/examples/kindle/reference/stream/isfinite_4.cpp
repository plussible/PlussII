#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  try {
    std::cout << words.isfinite().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isfinite: " << e.message() << "\n";
  }
  return 0;
}
