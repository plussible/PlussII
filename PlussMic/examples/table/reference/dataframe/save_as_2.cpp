#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_compact.json");
    file << "{\"id\":[101,102,103],\"city\":[\"Accra\",\"Tema\",\"Kumasi\"],\"units\":[2,1,4]}\n";
  }
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  orders.save_as("json", "orders_compact.json", {
      {"orient", std::string("columns")},
      {"pretty", false},
  });
  std::cout << orders << "\n";
  return 0;
}
