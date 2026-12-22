#include <pluss/tils/let.h>

struct Reading { double value; };
static_assert(!pluss::tils::let_payload<Reading>);
static_assert(!pluss::tils::let_payload<double>);

int main() {
  let scores = pluss::make_series({34.55, 79.24, 94.0, 23.0, 60.21, 77.38});
  pluss::tils::let copy = scores;
  return copy.numel() == 6 && scores.mean().numel() == 1 ? 0 : 1;
}
