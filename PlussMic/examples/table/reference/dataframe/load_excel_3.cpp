#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto first_sheet = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  auto second_sheet = DataFrame({
      {"id",     Shelf(pluss::make_series({201, 202}))},
      {"region", Shelf(pluss::make_note({"North", "South"}))},
  });
  pluss::loader::save_excel(pluss::loader::Workbook{{"Sheet1", first_sheet}, {"Regions", second_sheet}}, "workbook.xlsx");

  auto all_sheets = DataFrame::load_excel("workbook.xlsx", nullptr);
  std::cout << std::boolalpha << all_sheets.is_workbook() << "\n";

  for (const auto& [name, frame] : all_sheets.workbook()) {
    std::cout << name << " -> [" << frame.ncases() << " cs x " << frame.nfeatures() << " feat]\n";
  }
  return 0;
}
