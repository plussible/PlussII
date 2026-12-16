#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"apple", "3", "fig"}));
  std::cout << data.ne(3.0).tabelize().to_string() << "\n";
  return 0;
}
