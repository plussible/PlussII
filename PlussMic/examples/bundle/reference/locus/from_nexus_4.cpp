#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::bundle::Nexus;
using pluss::table::DataFrame;

int main() {
  const auto source = pluss::bundle::Nexus(std::vector<std::pair<std::string, pluss::table::DataFrame>>{});
  const auto data = Locus::from_nexus(source);
  std::cout << data.ntables() << "\n";
  return 0;
}
