#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // A band is drawn on a flat pane; asking for one on a three-dimensional pane is refused.
  auto fig = studio("band_errors");
  auto& pane = fig.pane3("Space");
  try {
    pane.band(pluss::make_series(std::vector<double>{1, 2}), pluss::make_series(std::vector<double>{1, 2}),
              pluss::make_series(std::vector<double>{2, 3}));
  } catch (const pluss::Error& e) { std::cout << e.message() << "\n"; }
}
