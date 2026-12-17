#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig"});
  std::cout << data.info_string() << "\n";
  return 0;
}
