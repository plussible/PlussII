#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  std::cout << data.to_string() << "\n";
  return 0;
}
