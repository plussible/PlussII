#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0}))}}),
  });
  data.save("axel.snapshot");
  const auto [depth, states, fields] = Axel::load("axel.snapshot").shape();
  std::cout << depth << " " << states << " " << fields << "\n";
  return 0;
}
