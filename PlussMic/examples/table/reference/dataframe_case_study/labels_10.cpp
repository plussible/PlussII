#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scaled = DataFrame({{"v", Shelf(pluss::make_series({10, 20, 30}))}})
      .labels().set(Shelf(pluss::make_series({100, 200, 300})));
  auto numeric = scaled.case_study().labels({300, 100});
  std::cout << numeric; std::cout << "\n";
  return 0;
}
