#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::pl;
  // Two names for three points, and a largest radius above 0.5, are both refused.
  auto fig = studio("bubble_chart_errors");
  auto& pane = fig.pane2("Errors");
  const auto x = pluss::make_series(std::vector<double>{1, 2, 3});
  const auto y = pluss::make_series(std::vector<double>{2, 3, 1});
  const auto size = pluss::make_series(std::vector<double>{10, 40, 90});
  try {
    flash::bubble_chart(pane, x, y, size, {"a", "b"});
  } catch (const pluss::Error& e) { std::cout << e.message() << "\n"; }
  try {
    flash::bubble_chart(pane, x, y, size, 0.9);
  } catch (const pluss::Error& e) { std::cout << e.message() << "\n"; }
}
