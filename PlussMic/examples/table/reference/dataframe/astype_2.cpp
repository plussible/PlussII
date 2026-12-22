#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto raw = DataFrame({
      {"student_id", pluss::make_series({101.0, 102.0, 103.0})},
      {"passed",     pluss::make_series({1.0, 0.0, 1.0})},
  }).title("raw");

  auto out = raw.astype({
      {"student_id", pluss::ScalarType::Int64},
      {"passed",     pluss::ScalarType::Bool},
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
