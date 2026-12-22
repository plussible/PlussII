#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.reshuffle() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reshuffle: " << e.message() << "\n";
  }
  return 0;
}
