#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // The getter returns the names; an empty list removes them again.
  auto fig = studio("point_labels_readback");
  auto& pane = fig.pane2("Readback");
  Trace& cloud = pane.cloud(pluss::make_series(std::vector<double>{1, 2}), pluss::make_series(std::vector<double>{1, 2}));
  std::cout << "default: " << cloud.point_labels().size() << " names\n";
  cloud.point_labels({"a", "b"});
  std::cout << "after point_labels({a, b}): " << cloud.point_labels().size() << " names\n";
  cloud.point_labels({});
  std::cout << "after point_labels({}): " << cloud.point_labels().size() << " names\n";
}
