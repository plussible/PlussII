#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide = DataFrame({
      {"id",        Shelf(pluss::make_series({1, 2}))},
      {"q1_sales",  Shelf(pluss::make_series({100.0, 150.0}))},
      {"q2_sales",  Shelf(pluss::make_series({110.0, 130.0}))},
  });
  DataFrame bad;
  try {
    auto same_result = bad.lengthen({"id"});
  } catch (const pluss::Error& e) {
    std::cout << "lengthen: " << e.message() << "\n";
  }
  return 0;
}
