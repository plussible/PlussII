#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({0.0, -1.0, 100.0}));
  const auto out = data.log();
  std::cout << out.tabelize().to_string() << "\nnulls: " << out.nnull() << ", nan: " << out.nnan() << ", neg inf: " << out.nneginf() << "\n";
  return 0;
}
