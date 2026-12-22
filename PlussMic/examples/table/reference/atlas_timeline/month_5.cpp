#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().month().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "month: " << e.message() << "\n";
  }
  return 0;
}
