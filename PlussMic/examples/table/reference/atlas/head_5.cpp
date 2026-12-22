#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.head(1).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "head: " << e.message() << "\n";
  }
  return 0;
}
