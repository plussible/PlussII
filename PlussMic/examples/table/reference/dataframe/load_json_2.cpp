#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_split.json");
    file << "{\n";
    file << "  \"columns\": [\"id\", \"city\", \"units\"],\n";
    file << "  \"data\": [\n";
    file << "    [101, \"Accra\", 2],\n";
    file << "    [102, \"Tema\", 1],\n";
    file << "    [103, \"Kumasi\", 4]\n";
    file << "  ]\n";
    file << "}\n";
  }
  auto orders_split = DataFrame::load_json("orders_split.json");
  std::cout << orders_split; std::cout << "\n";
  return 0;
}
