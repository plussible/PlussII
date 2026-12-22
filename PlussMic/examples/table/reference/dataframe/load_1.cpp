#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders.csv");
    file << "id,city,units\n";
    file << "101,Accra,2\n";
    file << "102,Tema,1\n";
    file << "103,Kumasi,4\n";
  }
  using namespace pluss::table;

  auto orders = DataFrame::load("csv", "orders.csv");
  std::cout << orders; std::cout << "\n";
  return 0;
}
