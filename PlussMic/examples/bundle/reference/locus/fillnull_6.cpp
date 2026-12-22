#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"events", Catalog({{"when", Stream(pluss::make_timeline({"2025-01-01T00:00:00Z", "2025-02-01T00:00:00Z", "2025-03-01T00:00:00Z"}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(pluss::make_timeline({"2000-01-01T00:00:00Z"})).catalog("events") << "\n";
  return 0;
}
