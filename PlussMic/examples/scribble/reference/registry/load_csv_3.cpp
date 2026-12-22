#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_csv("registry_states.csv");
  pluss::loader::ReadCsvOptions options;
  options.ncases = 2;
  std::cout << Registry::load_csv("registry_states.csv", options) << "\n";
  return 0;
}
