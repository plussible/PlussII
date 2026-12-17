#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  std::cout << data.to_json() << "\n";
  return 0;
}
