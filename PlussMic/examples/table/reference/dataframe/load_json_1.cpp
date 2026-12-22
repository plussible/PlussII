#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders.json");
    file << "[\n";
    file << "  {\"id\": 101, \"city\": \"Accra\", \"units\": 2},\n";
    file << "  {\"id\": 102, \"city\": \"Tema\", \"units\": 1},\n";
    file << "  {\"id\": 103, \"city\": \"Kumasi\", \"units\": 4}\n";
    file << "]\n";
  }
  using namespace pluss::table;

  auto orders = DataFrame::load_json("orders.json");
  std::cout << orders; std::cout << "\n";
  return 0;
}
