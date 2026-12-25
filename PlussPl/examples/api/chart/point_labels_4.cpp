#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // One name for each point: three names for two points are refused.
  auto fig = studio("point_labels_errors");
  auto& pane = fig.pane2("Errors");
  Trace& cloud = pane.cloud(pluss::make_series(std::vector<double>{1, 2}), pluss::make_series(std::vector<double>{1, 2}));
  try {
    cloud.point_labels({"a", "b", "c"});
  } catch (const pluss::Error& e) { std::cout << e.message() << "\n"; }
}
