#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  orders.save_excel("orders_with_case.xlsx", "Orders", /*add_cases=*/true,
                     /*header=*/true, /*null_rep=*/"", /*case_label=*/std::string{"case_id"});
  std::cout << orders << "\n";
  return 0;
}
