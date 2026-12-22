#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({" Accra ", "tema"}))},
      {"v", Slot(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.tracks({"city"}).nt().upper() << "\n";
  return 0;
}
