#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({0.0, 5.0, 10.0}))},
  });
  std::cout << data.bucketize("v", {0.0, 5.0, 10.0, 15.0}, {}, true, true) << "\n";
  return 0;
}
