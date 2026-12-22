#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.maxstate() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "maxstate: " << e.message() << "\n";
  }
  return 0;
}
