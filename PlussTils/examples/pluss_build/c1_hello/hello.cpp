#include <pluss/pluss.h>
#include <pluss/tils.h>

int main() {
  const auto sales = pluss::make_series({120.0, 80.0, 45.5, 60.0});
  pluss::tils::println("{} sales, total {}, mean {}", sales.numel(), sales.sum().item<double>(), sales.mean().item<double>());
}
