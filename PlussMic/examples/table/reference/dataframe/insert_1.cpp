#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto students = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"score", Shelf(pluss::make_series({88.5, 92.0, 79.5}))},
  });
  std::cout << students; std::cout << "\n";
  auto with_grade = students.insert(1, "grade", Shelf(pluss::make_note({"B", "A", "C"})));
  std::cout << with_grade; std::cout << "\n";
  return 0;
}
