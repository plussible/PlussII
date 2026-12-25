#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // The last argument is the radius of the largest bubble as a share of the plot: 0.04 and 0.15 side by side.
  auto fig = studio("bubble_chart_largest");
  const auto x = pluss::make_series(std::vector<double>{1, 2, 3, 4});
  const auto y = pluss::make_series(std::vector<double>{3, 1, 4, 2});
  const auto size = pluss::make_series(std::vector<double>{5, 20, 45, 80});
  flash::bubble_chart(fig.pane2("largest 0.04"), x, y, size, 0.04);
  flash::bubble_chart(fig.pane2("largest 0.15"), x, y, size, 0.15);
  fig.save_svg("bubble_chart_3.svg");
}
