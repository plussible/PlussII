#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-02-29T00:00:00Z", "2023-02-28T00:00:00Z", "2023-02-27T00:00:00Z"}))}}),
  });
  std::cout << data.tl().month_end() << "\n";
  return 0;
}
