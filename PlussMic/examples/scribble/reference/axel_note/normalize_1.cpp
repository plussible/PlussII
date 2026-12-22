#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"w", Slot(pluss::make_note({"cafe\u0301"}))}}),
  });
  std::cout << data.nt().length().registry(0) << "\n";
  std::cout << data.nt().normalize().nt().length().registry(0) << "\n";
  return 0;
}
