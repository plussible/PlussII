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
  auto orders = DataFrame::load("csv", "orders.csv");
  pluss::loader::Config config{{"ncases", std::int64_t{2}}};
  auto preview = DataFrame::load("csv", "orders.csv", config);
  std::cout << preview; std::cout << "\n";
  return 0;
}
