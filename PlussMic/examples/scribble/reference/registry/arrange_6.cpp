#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  try {
    std::cout << data.arrange({"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "arrange: " << e.message() << "\n";
  }
  return 0;
}
