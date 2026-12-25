#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // Without names: one bubble for each point.
  auto fig = studio("bubble_chart_plain");
  auto& pane = fig.pane2("No names");
  flash::bubble_chart(pane, pluss::make_series(std::vector<double>{1, 2, 3, 4}), pluss::make_series(std::vector<double>{3, 1, 4, 2}),
                      pluss::make_series(std::vector<double>{5, 20, 45, 80}));
  fig.save_svg("bubble_chart_2.svg");
}
