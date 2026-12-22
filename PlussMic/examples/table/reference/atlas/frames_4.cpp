#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.frames().size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "frames: " << e.message() << "\n";
  }
  return 0;
}
