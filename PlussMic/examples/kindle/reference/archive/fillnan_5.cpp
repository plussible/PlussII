#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.fillnan(pluss::mic::FillValue(0.0)) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnan: " << e.message() << "\n";
  }
  return 0;
}
