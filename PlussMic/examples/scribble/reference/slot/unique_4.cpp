#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  std::cout << std::boolalpha << data.unique() << "\n";
  return 0;
}
