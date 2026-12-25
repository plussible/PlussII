#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // The same three slices twice: a whole pie, then a ring with the middle half empty.
  auto fig = studio("hole_pie_and_ring");
  auto& whole = fig.pane2("Whole pie");
  whole.wedge(pluss::make_series(std::vector<double>{45, 30, 25}), {"North", "South", "East"});
  auto& ring = fig.pane2("Ring");
  ring.wedge(pluss::make_series(std::vector<double>{45, 30, 25}), {"North", "South", "East"}).hole(0.5);
  fig.save_svg("hole_1.svg");
}
