#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << std::boolalpha << (data.label().has()) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "has: " << e.message() << "\n";
  }
  return 0;
}
