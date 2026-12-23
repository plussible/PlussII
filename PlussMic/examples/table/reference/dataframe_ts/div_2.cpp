#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"})));
  auto right = DataFrame(
      {{"sales", Shelf(pluss::make_series({10.0, 5.0, 3.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"})));
  auto out_backward = left.ts().div(right, TsAlignMode::Backward);
  std::cout << out_backward; std::cout << "\n";
  return 0;
}
