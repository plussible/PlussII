#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.distinct() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "distinct: " << e.message() << "\n";
  }
  return 0;
}
