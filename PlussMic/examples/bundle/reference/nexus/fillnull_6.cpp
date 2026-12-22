#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"events", DataFrame({{"when", Shelf(pluss::make_timeline({"2025-01-01T00:00:00Z", "2025-02-01T00:00:00Z", "2025-03-01T00:00:00Z"}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(pluss::make_timeline({"2000-01-01T00:00:00Z"})).frame("events") << "\n";
  return 0;
}
