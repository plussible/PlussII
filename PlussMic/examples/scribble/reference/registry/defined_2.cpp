#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  std::cout << std::boolalpha << data.defined() << "\n";
  return 0;
}
