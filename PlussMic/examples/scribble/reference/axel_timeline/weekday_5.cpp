#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().weekday().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "weekday: " << e.message() << "\n";
  }
  return 0;
}
