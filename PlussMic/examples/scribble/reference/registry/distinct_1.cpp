#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"n", Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0}))},
  });
  std::cout << data.distinct() << "\n";
  return 0;
}
