#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"apple", "pear", "fig", "pear"}));
  try {
    std::cout << data.between("b", "g").to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "between: " << e.message() << "\n";
  }
  return 0;
}
