#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline(
      {"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-01T00:00:00Z"}));
  auto out9 = events.replace(
      pluss::make_timeline({"2024-01-01T00:00:00Z"}),
      pluss::make_timeline({"2024-06-15T00:00:00Z"}));
  std::cout << out9; std::cout << "\n";
  auto gaps = Shelf(pluss::duration::nanos({1'000'000'000LL, 9, -2'000'000'000LL}));

  auto out9b = gaps.replace(pluss::duration::nanos(9), pluss::duration::nanos(-11));
  std::cout << "check: " << std::boolalpha << (out9b.as_duration().host() ==
         std::vector<std::int64_t>({1'000'000'000LL, -11, -2'000'000'000LL})) << "\n";

  auto nulled = out9b.replace(pluss::duration::nanos(-11), pluss::series::null);
  std::cout << "check: " << std::boolalpha << (nulled.isnull().as_series().host<bool>() ==
         std::vector<bool>({false, true, false})) << "\n";
  return 0;
}
