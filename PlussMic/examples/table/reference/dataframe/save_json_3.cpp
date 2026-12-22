#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_split.json");
    file << "{\n";
    file << "  \"columns\": [\"id\", \"city\"],\n";
    file << "  \"data\": [\n";
    file << "    [101, \"Accra\"],\n";
    file << "    [102, \"Tema\"]\n";
    file << "  ]\n";
    file << "}\n";
  }
  auto orders = DataFrame({
      {"id",   pluss::make_series({101, 102})},
      {"city", pluss::make_note({"Accra", "Tema"})},
  });
  orders.save_json("orders_split.json", {{"orient", std::string("split")}});
  std::cout << orders << "\n";
  return 0;
}
