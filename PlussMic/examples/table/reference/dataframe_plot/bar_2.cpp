#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exams = DataFrame({
      {"student", Shelf(pluss::make_note({"Laurel", "Kojo", "Ama"}))},
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 79.0, 95.0}))},
  });

  auto chart = exams.plot().bar("student", {"midterm", "final"});

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
