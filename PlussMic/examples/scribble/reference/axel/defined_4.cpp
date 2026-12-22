#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  if (data.defined()) {
    std::cout << data.depth() << "\n";
  } else {
    std::cout << "no value\n";
  }
  return 0;
}
