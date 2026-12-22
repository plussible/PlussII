#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  std::cout << data.to_string() << "\n";
  return 0;
}
