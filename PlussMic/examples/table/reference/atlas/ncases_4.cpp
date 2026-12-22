#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ncases() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ncases: " << e.message() << "\n";
  }
  return 0;
}
