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
      {"city", Slot(pluss::make_note({"Ho", "Accra"}))},
      {"id", Slot(pluss::make_series({3.0, 1.0}))},
  });
  const auto matched = people.match(other);
  std::cout << matched.left << "\n" << matched.right << "\n";
  return 0;
}
