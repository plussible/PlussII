#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.tl().weekend() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "weekend: " << e.message() << "\n";
  }
  return 0;
}
