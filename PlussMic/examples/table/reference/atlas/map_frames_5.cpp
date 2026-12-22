#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const Atlas data;
  try {
    std::cout << data.map_frames([](const DataFrame& c) { return c; }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map_frames: " << e.message() << "\n";
  }
  return 0;
}
