#include <pluss/pluss.h>

#include <iostream>
#include <string_view>
#include <vector>

int main() {
  using namespace pluss::pl;
  // Names from a list built at run time, with a largest radius of 0.1.
  auto fig = studio("bubble_chart_range");
  auto& pane = fig.pane2("Names from a list");
  const std::vector<std::string_view> names{"east", "west", "north"};
  Trace& bubbles = flash::bubble_chart(pane, pluss::make_series(std::vector<double>{1, 2, 3}), pluss::make_series(std::vector<double>{2, 3, 1}),
                                       pluss::make_series(std::vector<double>{10, 40, 90}), pluss::RangeView<std::string_view>(names), 0.1);
  std::cout << "largest: " << bubbles.bubble_share() << ", names: " << bubbles.point_labels().size() << "\n";
  fig.save_svg("bubble_chart_4.svg");
}
