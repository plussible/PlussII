#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.keyaxis().prefix("a") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "prefix: " << e.message() << "\n";
  }
  return 0;
}
