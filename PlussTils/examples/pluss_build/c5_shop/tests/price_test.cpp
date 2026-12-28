#include <pricing/price.h>

int main() {
  const auto taxed = pricing::with_tax(pluss::make_series({100.0}), 0.5);
  return taxed.sum().item<double>() == 150.0 ? 0 : 1;
}
