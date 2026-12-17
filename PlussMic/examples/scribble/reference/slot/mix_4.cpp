#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.0, 2.0});
  std::cout << data.ptype() << "\n";
  return 0;
}
