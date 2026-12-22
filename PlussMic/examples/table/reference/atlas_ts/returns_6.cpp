#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().returns(1).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "returns: " << e.message() << "\n";
  }
  return 0;
}
