#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // The getter reads the share back; a pie starts with no hole, and 0 puts it back.
  auto fig = studio("hole_readback");
  auto& pane = fig.pane2("Readback");
  Trace& pie = pane.wedge(pluss::make_series(std::vector<double>{1, 2, 3}));
  std::cout << "default: " << pie.hole() << "\n";
  pie.hole(0.6);
  std::cout << "after hole(0.6): " << pie.hole() << "\n";
  pie.hole(0.0);
  std::cout << "after hole(0): " << pie.hole() << "\n";
}
