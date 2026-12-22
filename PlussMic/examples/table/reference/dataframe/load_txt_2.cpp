#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders.txt");
    file << "id\tcity\tunits\n101\tAccra\t2\n102\tTema\t1\n103\tKumasi\t4\n";
  }
  auto preview = DataFrame::load_txt("orders.txt", {
      {"sep", std::string("\t")},
      {"ncases", std::int64_t{2}},
  });
  std::cout << preview; std::cout << "\n";
  return 0;
}
