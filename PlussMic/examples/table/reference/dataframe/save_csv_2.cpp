#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_with_case.csv");
    file << "case_id,order_id,city,units\n";
    file << "0,101,Accra,2\n";
    file << "1,102,Tema,1\n";
    file << "2,103,Kumasi,4\n";
  }
  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units",    Shelf(pluss::make_series({2, 1, 4}))},
  });
  orders.save_csv("orders_with_case.csv", /*add_cases=*/true, /*header=*/true, ',',
                   /*null_rep=*/"", /*case_label=*/std::string{"case_id"});
  std::cout << orders << "\n";
  return 0;
}
