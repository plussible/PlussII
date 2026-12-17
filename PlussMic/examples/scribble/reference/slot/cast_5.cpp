#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"pear"}));
  try {
    std::cout << data.cast().series() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
