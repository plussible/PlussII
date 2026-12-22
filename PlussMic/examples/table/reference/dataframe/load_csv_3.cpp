#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders.csv");
    file << "order_id,city,product,units,unit_price\n";
    file << "101,Accra,Laptop,2,1200\n";
    file << "102,Accra,Headphones,5,45.5\n";
    file << "103,Tema,Laptop,1,1150\n";
    file << "104,Tema,Monitor,3,320\n";
  }
  auto orders = DataFrame::load_csv("orders.csv");
  auto by_order_id = DataFrame::load_csv(
      "orders.csv", ',', std::nullopt, std::vector<std::string>{}, std::string{"order_id"});
  std::cout << by_order_id << "\n";
  return 0;
}
