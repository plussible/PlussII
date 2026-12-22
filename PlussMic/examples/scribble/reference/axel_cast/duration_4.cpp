#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"ns", Slot(pluss::make_note({"pear"}))}}),
  });
  try {
    std::cout << data.cast().duration().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
