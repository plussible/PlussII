#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0}));
  std::cout << data.push(pluss::make_note({"fig"})) << "\n";
  return 0;
}
