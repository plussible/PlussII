#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"id", Slot(pluss::make_note({"a", "b"}))},
      {"x", Slot(pluss::make_series({1.0, 2.0}))},
      {"y", Slot(pluss::make_series({3.0, 4.0}))},
  });
  try {
    std::cout << data.lengthen({"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lengthen: " << e.message() << "\n";
  }
  return 0;
}
