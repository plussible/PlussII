#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

using pluss::scribble::Axel;

int main() {
  std::ofstream("other.txt") << "hello";
  try {
    std::cout << Axel::load("other.txt") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load: " << e.message() << "\n";
  }
  return 0;
}
