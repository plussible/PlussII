#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  data.show(std::cout);
  std::cout << "\n";
  return 0;
}
