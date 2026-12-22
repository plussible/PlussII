#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z"}))}, {"score", Stream(pluss::make_series({1.0}))}}),
  });
  std::cout << data.keyaxis().duration().catalog(0).nkeys() << "\n";
  return 0;
}
