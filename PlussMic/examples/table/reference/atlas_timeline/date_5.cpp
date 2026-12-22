#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().date().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "date: " << e.message() << "\n";
  }
  return 0;
}
