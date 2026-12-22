#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  data.show(std::cout);
  std::cout << "\n";
  return 0;
}
