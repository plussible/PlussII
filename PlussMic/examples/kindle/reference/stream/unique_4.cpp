#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  std::cout << std::boolalpha << data.unique() << "\n";
  return 0;
}
