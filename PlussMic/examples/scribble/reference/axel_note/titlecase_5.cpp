#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.nt().titlecase().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "titlecase: " << e.message() << "\n";
  }
  return 0;
}
