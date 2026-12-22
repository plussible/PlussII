#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto gaps = Shelf(pluss::duration::nanos({1'000'000'000LL, pluss::Duration::kNaT,
                                             -2'000'000'000LL}));
  auto out4 = gaps.fillnull(pluss::duration::nanos(9));
  std::cout << "check: " << std::boolalpha << (out4.as_duration().host() ==
         std::vector<std::int64_t>({1'000'000'000LL, 9, -2'000'000'000LL})) << "\n";
  std::cout << "check: " << std::boolalpha << (!out4.isnull().any().as_series().items<bool>().front()) << "\n";
  return 0;
}
