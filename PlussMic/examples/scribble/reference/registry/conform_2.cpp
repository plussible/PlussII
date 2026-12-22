#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto other = Registry({
      {"city", Slot(pluss::make_note({"a", "b", "c", "d"}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << people.conform(other) << "\n";
  return 0;
}
