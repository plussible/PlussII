#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto grades = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen"})},
      {"assignment", pluss::make_series({9.5, 8.0, 7.5})},
      {"final", pluss::make_series({28.0, 24.0, 21.5})},
  }, pluss::make_note({"s1", "s2", "s3"})).title("grades");

  auto total_shelf = Shelf(pluss::make_series({37.5, 32.0, 29.0}));
  auto out1 = grades.assign("total", total_shelf);
  std::cout << out1; std::cout << "\n";

  auto out2 = grades.assign("total", [](const DataFrame& df) {
    return df.features("assignment") + df.features("final");
  });
  std::cout << out2; std::cout << "\n";
  return 0;
}
