#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "pear"}), pluss::make_series({true, false}));
  std::cout << data.as_note() << "\n";
  std::cout << data.notnull() << "\n";
  return 0;
}
