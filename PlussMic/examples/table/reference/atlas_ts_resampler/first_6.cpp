#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().resample("D").first().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "first: " << e.message() << "\n";
  }
  return 0;
}
