#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({" Accra ", "tema"}))},
      {"v", Slot(pluss::make_series({1.0, 2.0}))},
  });
  const auto picked = data.fieldaxis().note();
  for (const auto& field : picked.tracks()) std::cout << field << " ";
  std::cout << "\n";
  return 0;
}
