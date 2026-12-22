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
  DataFrame bad;
  try {
    auto block = bad.zoom(0, 2, 0, 2);
  } catch (const pluss::Error& e) {
    std::cout << "zoom: " << e.message() << "\n";
  }
  return 0;
}
