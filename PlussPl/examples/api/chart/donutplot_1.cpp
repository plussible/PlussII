#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // The default donut leaves the middle half of the radius empty.
  auto fig = studio("donutplot_default");
  auto& pane = fig.pane2("Sales by region");
  flash::donutplot(pane, pluss::make_series(std::vector<double>{45, 30, 25}), {"North", "South", "East"});
  fig.save_svg("donutplot_1.svg");
}
