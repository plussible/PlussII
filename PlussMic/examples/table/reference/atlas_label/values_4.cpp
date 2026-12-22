#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.label().values() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "values: " << e.message() << "\n";
  }
  return 0;
}
