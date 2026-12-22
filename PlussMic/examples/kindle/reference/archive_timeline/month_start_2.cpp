#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-03-01T00:00:00Z", "2024-03-02T00:00:00Z"}))}}),
  });
  std::cout << data.tl().month_start() << "\n";
  return 0;
}
