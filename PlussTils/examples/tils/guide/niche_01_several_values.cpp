#include <pluss/tils/niche.h>

int main() {
  pluss::tils::OutputEngine out;
  // One let binds both names. The type of each is the type of its value, and neither can be assigned again.
  let low, high = pluss::make_series({3.0, 5.0}), pluss::make_series({9.0, 7.0});
  out.writeln("low sums to", low.sum().item<double>());
  out.writeln("high sums to", high.sum().item<double>());
  return 0;
}
