#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.shuffle(7) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shuffle: " << e.message() << "\n";
  }
  return 0;
}
