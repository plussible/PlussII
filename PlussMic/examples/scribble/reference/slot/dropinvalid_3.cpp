#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a", "b"}), pluss::make_series({true, false}));
  std::cout << data.dropinvalid() << "\n";
  return 0;
}
