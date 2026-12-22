#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"b", Slot(pluss::make_series({4.0, 5.0, 6.0}))},
  });
  std::cout << data.transpose().transpose() << "\n";
  return 0;
}
