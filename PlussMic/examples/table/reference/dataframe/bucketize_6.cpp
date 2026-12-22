#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings2 = DataFrame({
      {"amount", Shelf(pluss::make_series({0.0, 10.0, 20.0, 30.0}))},
  });
  DataFrame bad;
  try {
    auto bucketed2 = bad.bucketize(
        {0.0, 10.0, 20.0, 30.0, 40.0}, {100, 200, 300, 400},
        /*right=*/false);
  } catch (const pluss::Error& e) {
    std::cout << "bucketize: " << e.message() << "\n";
  }
  return 0;
}
