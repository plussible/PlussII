#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().epoch().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "epoch: " << e.message() << "\n";
  }
  return 0;
}
