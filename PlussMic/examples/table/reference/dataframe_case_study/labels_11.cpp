#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scaled = DataFrame({{"v", Shelf(pluss::make_series({10, 20, 30}))}})
      .labels().set(Shelf(pluss::make_series({100, 200, 300})));
  std::vector<std::int64_t> numeric_keys{200, 100};
  auto numeric_from_range = scaled.case_study().labels(
      numeric_keys);
  std::cout << numeric_from_range; std::cout << "\n";
  return 0;
}
