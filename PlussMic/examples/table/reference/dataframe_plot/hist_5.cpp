#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });
  std::vector<std::string_view> names{"midterm", "final"};
  auto chart = exams.plot().hist(names, 15);
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
