#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().floor("day").frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "floor: " << e.message() << "\n";
  }
  return 0;
}
