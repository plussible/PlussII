#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // A larger hole makes a thinner ring; a hole of 0 gives back a whole pie.
  auto fig = studio("donutplot_hole");
  const auto values = pluss::make_series(std::vector<double>{4, 3, 2, 1});
  flash::donutplot(fig.pane2("hole 0.75"), values, {"a", "b", "c", "d"}, 0.75);
  flash::donutplot(fig.pane2("hole 0"), values, {"a", "b", "c", "d"}, 0.0);
  fig.save_svg("donutplot_2.svg");
}
