#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.slice_depth(0, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "slice_depth: " << e.message() << "\n";
  }
  return 0;
}
