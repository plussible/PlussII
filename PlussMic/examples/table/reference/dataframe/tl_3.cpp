#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"ordered_at", Shelf(pluss::make_timeline({"2024-01-02T00:00:00Z", "2024-02-20T00:00:00Z", "2024-03-10T00:00:00Z"}))},
  });
  std::cout << orders.features({"ordered_at"}).tl().month() << "\n";
  return 0;
}
