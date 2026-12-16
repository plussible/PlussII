#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"apple", "pear", "apple", "fig"}));
  std::cout << words.replace(pluss::make_note({"apple"}), pluss::make_note({"plum"})).to_string() << "\n";
  std::cout << words.replace(pluss::make_note({"apple"}), pluss::series::null).to_string() << "\n";
  return 0;
}
