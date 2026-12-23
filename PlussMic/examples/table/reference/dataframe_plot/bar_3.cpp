#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exams = DataFrame({
      {"student", Shelf(pluss::make_note({"Laurel", "Kojo", "Ama"}))},
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 79.0, 95.0}))},
  });
  std::vector<std::string_view> y_names{"midterm", "final"};
  auto chart = exams.plot().bar("student", y_names);
  chart.save_pdf("exams.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
