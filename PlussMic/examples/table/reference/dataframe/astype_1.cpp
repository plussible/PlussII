#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto raw = DataFrame({
      {"student_id", pluss::make_series({101.0, 102.0, 103.0})},
      {"passed",     pluss::make_series({1.0, 0.0, 1.0})},
  }).title("raw");

  auto passed_bool = raw.features({"passed"}).astype(pluss::ScalarType::Bool);
  std::cout << passed_bool; std::cout << "\n";
  auto out = raw.update(passed_bool);
  std::cout << out; std::cout << "\n";
  return 0;
}
