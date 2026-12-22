#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto grades_with_attendance = DataFrame({
      {"student",    Shelf(pluss::make_note({"Ada", "Ada", "Kojo", "Kojo"}))},
      {"term",       Shelf(pluss::make_note({"mid", "final", "mid", "final"}))},
      {"score",      Shelf(pluss::make_series({88.0, 91.0, 84.0, 89.0}))},
      {"attendance", Shelf(pluss::make_series({95.0, 90.0, 98.0, 92.0}))},
  });

  auto keyed_multi = grades_with_attendance.labels().set({"student", "term"}, true, "|");
  auto wide = keyed_multi.unstack("term");
  std::cout << wide; std::cout << "\n";
  return 0;
}
