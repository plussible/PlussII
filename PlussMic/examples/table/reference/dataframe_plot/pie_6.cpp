#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto empty_after_filter = DataFrame({
      {"spend", Shelf(pluss::make_series({0.0, -5.0, -10.0}))},
  });

  try {
    auto bad = empty_after_filter.plot().pie("spend");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
