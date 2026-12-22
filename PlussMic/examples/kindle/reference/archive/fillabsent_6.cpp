#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.fillabsent(pluss::mic::FillValue(0.0)) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillabsent: " << e.message() << "\n";
  }
  return 0;
}
