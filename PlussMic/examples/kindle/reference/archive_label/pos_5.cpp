#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.label().pos("mon") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pos: " << e.message() << "\n";
  }
  return 0;
}
