#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().leap().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "leap: " << e.message() << "\n";
  }
  return 0;
}
