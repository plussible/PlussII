#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  std::cout << words.fillnull("none").to_string() << "\n";
  return 0;
}
