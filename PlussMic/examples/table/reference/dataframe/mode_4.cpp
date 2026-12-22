#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales_tied = DataFrame({
      {"region", Shelf(pluss::make_note({"West", "East", "West", "North", "East", "West"}))},
      {"units",  Shelf(pluss::make_series({2, 5, 2, 5, 3, 1}))},
  });
  DataFrame bad;
  try {
    auto common_tied = bad.mode();
  } catch (const pluss::Error& e) {
    std::cout << "mode: " << e.message() << "\n";
  }
  return 0;
}
