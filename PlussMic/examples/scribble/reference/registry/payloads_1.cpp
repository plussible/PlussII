#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  const auto payloads = data.payloads();
  std::cout << std::get<0>(payloads).size() << " series, " << std::get<1>(payloads).size() << " notes\n";
  return 0;
}
