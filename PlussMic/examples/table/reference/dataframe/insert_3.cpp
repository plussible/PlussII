#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto students = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"score", Shelf(pluss::make_series({88.5, 92.0, 79.5}))},
  });
  DataFrame bad;
  try {
    auto with_grade = bad.insert(1, "grade", Shelf(pluss::make_note({"B", "A", "C"})));
  } catch (const pluss::Error& e) {
    std::cout << "insert: " << e.message() << "\n";
  }
  return 0;
}
