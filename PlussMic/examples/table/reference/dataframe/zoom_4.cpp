#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto grid = DataFrame({
      {"w", pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4})},
      {"x", pluss::make_series(std::vector<std::int64_t>{5, 6, 7, 8})},
      {"y", pluss::make_series(std::vector<std::int64_t>{9, 10, 11, 12})},
      {"z", pluss::make_series(std::vector<std::int64_t>{13, 14, 15, 16})},
  }).labels().set(pluss::make_note({"r0", "r1", "r2", "r3"}));
  auto via_zoom = grid.zoom(1, 4, 2, 4);
  auto via_case_study = grid.case_study().slice(1, 4)
                            .features({"y", "z"});

  std::cout << via_zoom; std::cout << "\n";
  return 0;
}
