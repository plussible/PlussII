#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fieldaxis().note().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "note: " << e.message() << "\n";
  }
  return 0;
}
