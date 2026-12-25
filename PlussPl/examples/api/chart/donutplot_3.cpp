#include <pluss/pluss.h>

#include <iostream>
#include <string_view>
#include <vector>

int main() {
  using namespace pluss::pl;
  // The names can come from a list built at run time; the trace that comes back reports the hole.
  auto fig = studio("donutplot_names");
  auto& pane = fig.pane2("Names from a list");
  const std::vector<std::string_view> names{"Tables", "Chairs", "Storage"};
  Trace& ring = flash::donutplot(pane, pluss::make_series(std::vector<double>{5, 3, 2}), pluss::RangeView<std::string_view>(names));
  std::cout << "hole: " << ring.hole() << "\n";
  fig.save_svg("donutplot_3.svg");
}
