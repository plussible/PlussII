#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"w", Slot(pluss::make_note({"Banana", "apple"}))}}),
  });
  std::cout << data.nt().count("a").registry(0) << "\n";
  return 0;
}
