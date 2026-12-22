#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().weekend().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "weekend: " << e.message() << "\n";
  }
  return 0;
}
