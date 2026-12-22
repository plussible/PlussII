#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().fmt("%Y").frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fmt: " << e.message() << "\n";
  }
  return 0;
}
