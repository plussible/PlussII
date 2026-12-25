#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // A thin ring and a thick one: the share is the part of the radius that stays empty.
  auto fig = studio("hole_widths");
  auto& thin = fig.pane2("hole(0.8)");
  thin.wedge(pluss::make_series(std::vector<double>{4, 3, 2, 1}), {"a", "b", "c", "d"}).hole(0.8);
  auto& thick = fig.pane2("hole(0.2)");
  thick.wedge(pluss::make_series(std::vector<double>{4, 3, 2, 1}), {"a", "b", "c", "d"}).hole(0.2);
  fig.save_svg("hole_2.svg");
}
