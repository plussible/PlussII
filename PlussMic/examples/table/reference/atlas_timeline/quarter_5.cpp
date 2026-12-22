#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().quarter().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "quarter: " << e.message() << "\n";
  }
  return 0;
}
