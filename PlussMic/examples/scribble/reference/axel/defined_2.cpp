#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  std::cout << std::boolalpha << (data.defined()) << "\n";
  return 0;
}
