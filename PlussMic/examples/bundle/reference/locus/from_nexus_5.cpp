#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::bundle::Nexus;
using pluss::table::DataFrame;

int main() {
  auto source = pluss::bundle::Nexus({{"orders", pluss::table::DataFrame({{"order_id", pluss::table::Shelf(pluss::make_series({1.0}))}})}});
  const auto taken = std::move(source);
  try {
    std::cout << Locus::from_nexus(source).ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "from_nexus: " << e.message() << "\n";
  }
  return 0;
}
