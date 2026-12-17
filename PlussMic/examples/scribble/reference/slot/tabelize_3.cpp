#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a"}), pluss::make_series({false}));
  std::cout << data.tabelize().to_string() << "\n";
  return 0;
}
