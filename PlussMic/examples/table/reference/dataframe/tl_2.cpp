#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({1, 2, 3}))},
      {"ordered_at", Shelf(pluss::make_timeline({
          "2024-01-02T00:00:00Z",
          "2024-02-20T00:00:00Z",
          "2024-03-10T00:00:00Z",
      }))},
  });
  auto months = orders.features({"ordered_at"}).tl().month();
  std::cout << months; std::cout << "\n";
  return 0;
}
