#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"left", Catalog({{"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"b", Stream(pluss::make_series({4.0, 5.0}))}})},
      {"right", Catalog({{"c", Stream(pluss::make_series({7.0, 8.0, 9.0, 10.0}))}})},
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Strict;
  try {
    std::cout << data.nexus(policy).ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nexus: " << e.message() << "\n";
  }
  return 0;
}
