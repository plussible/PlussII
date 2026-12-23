#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbered = DataFrame({{"v", Shelf(pluss::make_series({4, 9, 16}))}})
      .labels().set(Shelf(pluss::make_series({10, 20, 30})));
  std::int32_t key = 30;
  auto by_int32 = numbered.case_study().labels(key);
  std::cout << by_int32; std::cout << "\n";
  return 0;
}
