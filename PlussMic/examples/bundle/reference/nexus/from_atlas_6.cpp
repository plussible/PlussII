#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::table::Atlas;

int main() {
  const auto atlas = pluss::table::Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 4.0}))}}),
  });
  const auto labels = Shelf(pluss::make_note({"same", "same"}));
  try {
    const auto data = Nexus::from_atlas(atlas, labels);
  } catch (const pluss::Error& e) {
    std::cout << "from_atlas: " << e.message() << "\n";
  }
  return 0;
}
