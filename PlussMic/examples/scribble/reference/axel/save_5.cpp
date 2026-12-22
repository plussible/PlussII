#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    data.save("axel.snapshot");
  } catch (const pluss::Error& e) {
    std::cout << "save: " << e.message() << "\n";
  }
  return 0;
}
