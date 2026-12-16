#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"apple", "pear"}));
  try {
    std::cout << words.replace(1.0, 2.0).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "replace: " << e.message() << "\n";
  }
  return 0;
}
