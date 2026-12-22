#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto edge_case = DataFrame({
      {"amount", Shelf(pluss::make_series({0.0, 10.0, 25.0}))},
  });

  auto default_lowest = edge_case.bucketize({0.0, 10.0, 20.0, 30.0});
  std::cout << default_lowest; std::cout << "\n";

  auto excluded_lowest = edge_case.bucketize(
      {0.0, 10.0, 20.0, 30.0}, {}, /*right=*/true, /*include_lowest=*/false);
  std::cout << excluded_lowest; std::cout << "\n";
  return 0;
}
