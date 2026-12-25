#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // The largest radius is a share of the plot from 0 to 0.5; anything else is refused.
  auto fig = studio("bubbles_errors");
  auto& pane = fig.pane2("Errors");
  Trace& cloud = pane.cloud(pluss::make_series(std::vector<double>{1, 2}), pluss::make_series(std::vector<double>{1, 2}),
                            pluss::make_series(std::vector<double>{3, 9}));
  for (const double largest : {0.6, -0.1}) {
    try {
      cloud.bubbles(largest);
    } catch (const pluss::Error& e) { std::cout << "bubbles(" << largest << "): " << e.message() << "\n"; }
  }
}
