#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.isnan() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isnan: " << e.message() << "\n";
  }
  return 0;
}
