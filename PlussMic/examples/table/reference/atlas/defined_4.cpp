#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  if (data.defined()) {
    std::cout << data.depth() << "\n";
  } else {
    std::cout << "no value\n";
  }
  return 0;
}
