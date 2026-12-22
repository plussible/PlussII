#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"when", Shelf(pluss::make_timeline({"2024-02-29T00:00:00Z", "2023-02-28T00:00:00Z", "2023-02-27T00:00:00Z"}))}}),
  });
  std::cout << data.tl().month_end().frame(0) << "\n";
  return 0;
}
