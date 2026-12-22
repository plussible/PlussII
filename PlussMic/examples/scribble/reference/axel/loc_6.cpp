#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.loc("tue") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "loc: " << e.message() << "\n";
  }
  return 0;
}
