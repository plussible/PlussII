#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.axis0_labels().has_value() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "axis0_labels: " << e.message() << "\n";
  }
  return 0;
}
