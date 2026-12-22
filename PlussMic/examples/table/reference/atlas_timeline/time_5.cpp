#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().time().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "time: " << e.message() << "\n";
  }
  return 0;
}
