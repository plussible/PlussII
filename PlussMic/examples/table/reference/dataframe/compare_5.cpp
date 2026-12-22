#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  auto per_feature = Shelf(pluss::make_series({84.0, 88.0}));
  DataFrame bad;
  try {
    auto out_feature = bad.compare(per_feature);
  } catch (const pluss::Error& e) {
    std::cout << "compare: " << e.message() << "\n";
  }
  return 0;
}
