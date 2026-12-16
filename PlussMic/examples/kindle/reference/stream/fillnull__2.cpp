#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  std::cout << words.fillnull_("none").to_string() << "\n";
  std::cout << words.to_string() << "\n";
  return 0;
}
