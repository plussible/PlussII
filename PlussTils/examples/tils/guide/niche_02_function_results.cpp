#include <pluss/tils/niche.h>

// A let function returns several values; the caller binds each one, and an underscore drops one it does not need.
let spread(const let& values) {
  return values.min(), values.max(), values.mean();
}

int main() {
  pluss::tils::OutputEngine out;
  let values = pluss::make_series({3.0, 9.0, 6.0});
  let low, high, _ = spread(values);
  out.writeln("range", low.item<double>(), "to", high.item<double>());
  return 0;
}
