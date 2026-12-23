#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  DataFrame df;
  try {
    std::cout << df.cast().series() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "series: " << e.message() << "\n";
  }
  return 0;
}
