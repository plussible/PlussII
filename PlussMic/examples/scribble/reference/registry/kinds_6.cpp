#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.kinds().has_value() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kinds: " << e.message() << "\n";
  }
  return 0;
}
