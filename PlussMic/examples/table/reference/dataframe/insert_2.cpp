#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto students = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"score", Shelf(pluss::make_series({88.5, 92.0, 79.5}))},
  });
  auto prepended = students.insert(0, "region", Shelf(pluss::make_note({"East", "West", "East"})));
  std::cout << prepended; std::cout << "\n";
  auto appended = students.insert(100, "flag", Shelf(pluss::make_series({true, false, true})));
  std::cout << appended; std::cout << "\n";
  return 0;
}
