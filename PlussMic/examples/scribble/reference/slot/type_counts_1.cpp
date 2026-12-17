#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data.type_counts().at("Series") << "\n";
  std::cout << data.type_counts().at("Note") << "\n";
  return 0;
}
