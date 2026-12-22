#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.sample(1, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sample: " << e.message() << "\n";
  }
  return 0;
}
