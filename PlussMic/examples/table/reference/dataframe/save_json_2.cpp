#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_columns.json");
    file << "{\n";
    file << "  \"id\": [101, 102],\n";
    file << "  \"city\": [\"Accra\", \"Tema\"]\n";
    file << "}\n";
  }
  auto orders = DataFrame({
      {"id",   pluss::make_series({101, 102})},
      {"city", pluss::make_note({"Accra", "Tema"})},
  });
  orders.save_json("orders_columns.json", {{"orient", std::string("columns")}});
  std::cout << orders << "\n";
  return 0;
}
