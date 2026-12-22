#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  std::cout << std::boolalpha << (data.unique()) << "\n";
  return 0;
}
