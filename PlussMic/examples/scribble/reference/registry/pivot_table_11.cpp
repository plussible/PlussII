#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.pivot_table("a", "b", "c") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot_table: " << e.message() << "\n";
  }
  return 0;
}
