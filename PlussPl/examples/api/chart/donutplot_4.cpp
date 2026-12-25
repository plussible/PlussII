#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // A hole of 1 would leave nothing to draw and is refused.
  auto fig = studio("donutplot_errors");
  auto& pane = fig.pane2("Errors");
  try {
    flash::donutplot(pane, pluss::make_series(std::vector<double>{1, 2}), {"a", "b"}, 1.0);
  } catch (const pluss::Error& e) { std::cout << e.message() << "\n"; }
}
