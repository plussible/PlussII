#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // A cloud with sizes drawn as bubbles: the area of each disc follows its size.
  auto fig = studio("bubbles_basic");
  auto& pane = fig.pane2("Sales and profit");
  const auto x = pluss::make_series(std::vector<double>{1, 2, 3, 4, 5});
  const auto y = pluss::make_series(std::vector<double>{3, 5, 2, 6, 4});
  const auto size = pluss::make_series(std::vector<double>{10, 40, 90, 160, 250});
  pane.cloud(x, y, size).bubbles(0.1);
  fig.save_svg("bubbles_1.svg");
}
