#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().ewm(0.5).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ewm: " << e.message() << "\n";
  }
  return 0;
}
