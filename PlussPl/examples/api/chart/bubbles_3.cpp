#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // Sizes in the thousands and sizes below 1 give the same picture: only their ratios matter.
  auto fig = studio("bubbles_units");
  const auto x = pluss::make_series(std::vector<double>{1, 2, 3});
  const auto y = pluss::make_series(std::vector<double>{2, 3, 1});
  fig.pane2("sizes 1000, 2000, 4000").cloud(x, y, pluss::make_series(std::vector<double>{1000, 2000, 4000})).bubbles(0.15);
  fig.pane2("sizes 0.1, 0.2, 0.4").cloud(x, y, pluss::make_series(std::vector<double>{0.1, 0.2, 0.4})).bubbles(0.15);
  fig.save_svg("bubbles_3.svg");
}
