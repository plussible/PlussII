#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema", "Ho"}))}}),
  });
  try {
    std::cout << data.nt().encode("rot13").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "encode: " << e.message() << "\n";
  }
  return 0;
}
