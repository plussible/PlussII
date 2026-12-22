#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.9, 2.1, -0.5}))},
  });
  const auto converted = data.astype(pluss::codem::ScalarType::Int64);
  std::cout << converted << "\n";
  return 0;
}
