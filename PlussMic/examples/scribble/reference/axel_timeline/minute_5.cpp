#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().minute().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "minute: " << e.message() << "\n";
  }
  return 0;
}
