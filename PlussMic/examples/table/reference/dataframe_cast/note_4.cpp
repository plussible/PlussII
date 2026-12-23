#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  DataFrame df;
  try {
    std::cout << df.cast().note() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "note: " << e.message() << "\n";
  }
  return 0;
}
