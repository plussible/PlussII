#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().resample("D").nearest().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nearest: " << e.message() << "\n";
  }
  return 0;
}
