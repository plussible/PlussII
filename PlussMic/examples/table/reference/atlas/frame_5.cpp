#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "frame: " << e.message() << "\n";
  }
  return 0;
}
