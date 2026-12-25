#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // Four products: sales on x, profit on y, the area of each bubble follows the quantity sold, and each carries its name.
  auto fig = studio("bubble_chart_named");
  auto& pane = fig.pane2("Products");
  flash::bubble_chart(pane, pluss::make_series(std::vector<double>{120, 340, 90, 410}),
                      pluss::make_series(std::vector<double>{12, 45, -8, 30}),
                      pluss::make_series(std::vector<double>{30, 80, 15, 120}), {"Tables", "Chairs", "Shelves", "Phones"});
  fig.save_svg("bubble_chart_1.svg");
}
