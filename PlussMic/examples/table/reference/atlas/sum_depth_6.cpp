#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.sum_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sum_depth: " << e.message() << "\n";
  }
  return 0;
}
