#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_records.json");
    file << "[\n";
    file << "  {\n";
    file << "    \"id\": 101,\n";
    file << "    \"city\": \"Accra\"\n";
    file << "  },\n";
    file << "  {\n";
    file << "    \"id\": 102,\n";
    file << "    \"city\": \"Tema\"\n";
    file << "  }\n";
    file << "]\n";
  }
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",   pluss::make_series({101, 102})},
      {"city", pluss::make_note({"Accra", "Tema"})},
  });

  orders.save_json("orders_records.json");
  std::cout << orders << "\n";
  return 0;
}
