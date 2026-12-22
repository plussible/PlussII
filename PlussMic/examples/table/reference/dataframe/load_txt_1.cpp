#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders.txt");
    file << "id\tcity\tunits\n";
    file << "101\tAccra\t2\n";
    file << "102\tTema\t1\n";
    file << "103\tKumasi\t4\n";
  }
  using namespace pluss::table;

  pluss::loader::Config config{{"sep", std::string("\t")}};
  auto orders = DataFrame::load_txt("orders.txt", config);
  std::cout << orders; std::cout << "\n";
  return 0;
}
