#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig"});
  std::cout << data.to_string() << "\n";
  std::cout << data << "\n";
  return 0;
}
