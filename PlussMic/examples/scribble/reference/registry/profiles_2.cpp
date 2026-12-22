#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  for (const auto& [field, counts] : data.profiles()) std::cout << field << " " << counts.size() << "\n";
  return 0;
}
