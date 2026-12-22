#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0}))}}),
  },
      Slot(pluss::make_note({"mon"})));
  std::cout << data.to_json() << "\n";
  return 0;
}
