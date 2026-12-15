#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({0.0, -1.0, 100.0}));
  const auto out = data.log();
  std::cout << out.to_string() << "\nnulls: " << out.nnull() << ", nan: " << out.nnan() << ", neg inf: " << out.nneginf() << "\n";
  return 0;
}
