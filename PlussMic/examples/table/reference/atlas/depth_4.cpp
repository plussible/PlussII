#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "depth: " << e.message() << "\n";
  }
  return 0;
}
