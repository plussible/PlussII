#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // A share of 1 would leave nothing to draw, and a negative share has no meaning; both are refused.
  auto fig = studio("hole_errors");
  auto& pane = fig.pane2("Errors");
  Trace& pie = pane.wedge(pluss::make_series(std::vector<double>{1, 2, 3}));
  for (const double share : {1.0, -0.1}) {
    try {
      pie.hole(share);
    } catch (const pluss::Error& e) { std::cout << "hole(" << share << "): " << e.message() << "\n"; }
  }
}
