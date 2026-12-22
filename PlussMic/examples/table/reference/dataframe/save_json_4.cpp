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
  DataFrame bad;
  try {
    bad.save_json("orders_columns.json", {{"orient", std::string("columns")}});
  } catch (const pluss::Error& e) {
    std::cout << "save_json: " << e.message() << "\n";
  }
  return 0;
}
