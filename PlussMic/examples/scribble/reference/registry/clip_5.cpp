#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.clip(0.0, 1.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clip: " << e.message() << "\n";
  }
  return 0;
}
