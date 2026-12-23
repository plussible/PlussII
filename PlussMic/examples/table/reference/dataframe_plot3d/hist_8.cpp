#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  std::vector<double> xs, ys;
  for (int i = 0; i < 200; ++i) {
    xs.push_back(std::sin(static_cast<double>(i) * 0.1) * 5.0);
    ys.push_back(std::cos(static_cast<double>(i) * 0.13) * 5.0);
  }

  auto samples = DataFrame({
      {"a", Shelf(pluss::make_series(xs))},
      {"b", Shelf(pluss::make_series(ys))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot3d().hist("a", "b");
  } catch (const pluss::Error& e) {
    std::cout << "hist: " << e.message() << "\n";
  }
  return 0;
}
