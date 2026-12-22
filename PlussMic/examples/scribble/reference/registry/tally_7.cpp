#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.tally() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tally: " << e.message() << "\n";
  }
  return 0;
}
