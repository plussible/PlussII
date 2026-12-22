#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.label().values() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "values: " << e.message() << "\n";
  }
  return 0;
}
