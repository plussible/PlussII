#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.squeeze() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "squeeze: " << e.message() << "\n";
  }
  return 0;
}
