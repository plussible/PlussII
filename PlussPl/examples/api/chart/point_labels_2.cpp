#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // With bubbles the name sits beside the edge of each disc, so a large bubble pushes its name outward.
  auto fig = studio("point_labels_bubbles");
  auto& pane = fig.pane2("Regions");
  pane.cloud(pluss::make_series(std::vector<double>{1, 2, 3}), pluss::make_series(std::vector<double>{2, 3, 1}),
             pluss::make_series(std::vector<double>{10, 60, 200}))
      .bubbles(0.12)
      .point_labels({"small", "medium", "large"});
  fig.save_svg("point_labels_2.svg");
}
