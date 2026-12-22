#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.label().range().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "range: " << e.message() << "\n";
  }
  return 0;
}
