#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().day().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "day: " << e.message() << "\n";
  }
  return 0;
}
