#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // The same data with the largest bubble at 0.05 and at 0.2 of the smaller side of the plot area.
  auto fig = studio("bubbles_largest");
  const auto x = pluss::make_series(std::vector<double>{1, 2, 3, 4, 5});
  const auto y = pluss::make_series(std::vector<double>{3, 5, 2, 6, 4});
  const auto size = pluss::make_series(std::vector<double>{10, 40, 90, 160, 250});
  fig.pane2("bubbles(0.05)").cloud(x, y, size).bubbles(0.05);
  fig.pane2("bubbles(0.2)").cloud(x, y, size).bubbles(0.2);
  fig.save_svg("bubbles_2.svg");
}
