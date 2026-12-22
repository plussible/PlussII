#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_with_case.parquet");
    file << "| case_id | id  | city   | units |\n";
    file << "| 0       | 101 | Accra  | 2     |\n";
    file << "| 1       | 102 | Tema   | 1     |\n";
    file << "| 2       | 103 | Kumasi | 4     |\n";
  }
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  orders.save_parquet("orders_with_case.parquet", {
      {"addcases", true},
      {"caselabel", std::string("case_id")},
  });
  std::cout << orders << "\n";
  return 0;
}
