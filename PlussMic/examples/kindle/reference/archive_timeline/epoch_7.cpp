#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.tl().epoch() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "epoch: " << e.message() << "\n";
  }
  return 0;
}
