#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  try {
    std::cout << data.tally(std::vector<std::string_view>{"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tally: " << e.message() << "\n";
  }
  return 0;
}
