#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto mismatched = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"y", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"z", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  mismatched = mismatched.features({"x", "y", "z"});

  try {
    // A contrived example: size_feature named here doesn't exist on the frame.
    auto bad = mismatched.plot3d().scatter("x", "y", "z", "missing");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
