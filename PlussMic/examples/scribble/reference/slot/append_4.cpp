#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0}));
  const auto words = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.append(words) << "\n";
  return 0;
}
