#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.fillneginf(pluss::mic::FillValue(0.0)).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillneginf: " << e.message() << "\n";
  }
  return 0;
}
