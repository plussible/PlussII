#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.tally(std::vector<std::string_view>{"city"}) << "\n";
  return 0;
}
