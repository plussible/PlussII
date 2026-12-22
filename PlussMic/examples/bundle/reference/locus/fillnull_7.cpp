#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"jobs", Catalog({{"took", Stream(pluss::duration::seconds(std::vector<std::int64_t>{30, 0, 90}), pluss::make_series({true, false, true}))}})},
  });
  std::cout << data.fillnull(pluss::duration::seconds(std::vector<std::int64_t>{60})).catalog("jobs") << "\n";
  return 0;
}
