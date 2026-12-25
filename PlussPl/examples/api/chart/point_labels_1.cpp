#include <pluss/pluss.h>

int main() {
  using namespace pluss::pl;
  // A name beside each point of a cloud, in the order of the points.
  auto fig = studio("point_labels_basic");
  auto& pane = fig.pane2("Cities");
  pane.cloud(pluss::make_series(std::vector<double>{1, 2, 3}), pluss::make_series(std::vector<double>{2, 3, 1}))
      .point_labels({"Accra", "Kumasi", "Tamale"});
  fig.save_svg("point_labels_1.svg");
}
