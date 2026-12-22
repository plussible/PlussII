#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.keyaxis().like("sc") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "keyaxis: " << e.message() << "\n";
  }
  return 0;
}
