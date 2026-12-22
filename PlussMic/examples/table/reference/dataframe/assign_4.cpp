#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto grades = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen"})},
      {"assignment", pluss::make_series({9.5, 8.0, 7.5})},
      {"final", pluss::make_series({28.0, 24.0, 21.5})},
  }, pluss::make_note({"s1", "s2", "s3"})).title("grades");

  auto with_total = grades.assign("total", [](const DataFrame& df) {
    return df.features("assignment") + df.features("final");
  });
  auto doubled = with_total.assign("total", [](const DataFrame& df) {
    return df.features("total") * 2.0;
  });
  std::cout << doubled; std::cout << "\n";
  return 0;
}
