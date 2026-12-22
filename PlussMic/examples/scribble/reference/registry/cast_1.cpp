#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_note({"1", "2.5"}))},
  });
  std::cout << data.cast().series() << "\n";
  return 0;
}
