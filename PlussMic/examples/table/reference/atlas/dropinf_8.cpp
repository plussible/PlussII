#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.dropinf().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropinf: " << e.message() << "\n";
  }
  return 0;
}
