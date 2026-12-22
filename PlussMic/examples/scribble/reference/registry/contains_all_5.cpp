#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << std::boolalpha << none.contains_all({"a"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "contains_all: " << e.message() << "\n";
  }
  return 0;
}
