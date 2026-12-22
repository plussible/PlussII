#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  std::cout << std::boolalpha << (data.defined()) << "\n";
  return 0;
}
