#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ids = Shelf(pluss::make_note({"7", "42", "103"}));
  Shelf bad;
  try {
    auto zero_padded = bad.pad(4, TextAlign::Right, '0');
  } catch (const pluss::Error& e) {
    std::cout << "pad: " << e.message() << "\n";
  }
  return 0;
}
