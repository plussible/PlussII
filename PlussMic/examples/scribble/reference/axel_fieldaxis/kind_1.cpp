#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"id", Slot(pluss::make_series({1.0, 2.0}))}, {"city", Slot(pluss::make_note({"Accra", "Tema"}))}}),
  });
  const auto out = data.fieldaxis().kind(pluss::scribble::SlotKind::Series);
  for (const auto& name : out.registry(0).tracks()) std::cout << name << " ";
  std::cout << "\n";
  return 0;
}
