#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_outlier = Shelf(pluss::make_series({-5.0, 10.0, 70.0}));
  Shelf bad;
  try {
    auto out3 = bad.bucketize({0.0, 20.0, 40.0, 60.0});
  } catch (const pluss::Error& e) {
    std::cout << "bucketize: " << e.message() << "\n";
  }
  return 0;
}
