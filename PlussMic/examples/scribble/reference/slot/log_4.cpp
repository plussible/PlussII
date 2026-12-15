#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "text"});
  try {
    std::cout << mixed.log().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "log: " << e.message() << "\n";
  }
  return 0;
}
