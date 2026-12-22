#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().week().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "week: " << e.message() << "\n";
  }
  return 0;
}
