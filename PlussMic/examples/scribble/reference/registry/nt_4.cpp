#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({" Accra ", "tema", "Ho"}))},
      {"zone", Slot(pluss::make_note({"South", "South", "North"}))},
  });
  std::cout << data.nt().length() << "\n";
  return 0;
}
