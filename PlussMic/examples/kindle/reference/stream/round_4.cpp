#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  try {
    std::cout << Stream(pluss::make_note({"a", "b"})).round(1).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "round: " << e.message() << "\n";
  }
  return 0;
}
