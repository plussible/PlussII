#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.slice_frames(0, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "slice_frames: " << e.message() << "\n";
  }
  return 0;
}
