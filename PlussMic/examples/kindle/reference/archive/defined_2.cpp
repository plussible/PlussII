#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  std::cout << std::boolalpha << (data.defined()) << "\n";
  return 0;
}
