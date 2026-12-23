#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto single_row = DataFrame({
      {"score", Shelf(pluss::make_series({71.0}))},
  });

  try {
    auto bad = single_row.plot().bootstrap("score");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
