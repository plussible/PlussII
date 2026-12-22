#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << std::boolalpha << (data.empty()) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "empty: " << e.message() << "\n";
  }
  return 0;
}
