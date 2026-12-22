#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  std::cout << std::boolalpha << data.unique() << "\n";
  return 0;
}
