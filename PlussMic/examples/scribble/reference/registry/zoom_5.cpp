#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.zoom(0, 1, 0, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "zoom: " << e.message() << "\n";
  }
  return 0;
}
