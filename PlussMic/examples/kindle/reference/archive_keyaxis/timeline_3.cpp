#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"took", Stream(pluss::duration::seconds(std::vector<std::int64_t>{30}))}, {"score", Stream(pluss::make_series({1.0}))}}),
  });
  std::cout << data.keyaxis().timeline().catalog(0).nkeys() << "\n";
  return 0;
}
