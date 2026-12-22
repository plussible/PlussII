#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_out.csv");
    file << "order_id,city,units\n";
    file << "101,Accra,2\n";
    file << "102,Tema,1\n";
    file << "103,Kumasi,4\n";
  }
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units",    Shelf(pluss::make_series({2, 1, 4}))},
  });
  DataFrame bad;
  try {
    bad.save_csv("orders_out.csv");
  } catch (const pluss::Error& e) {
    std::cout << "save_csv: " << e.message() << "\n";
  }
  return 0;
}
