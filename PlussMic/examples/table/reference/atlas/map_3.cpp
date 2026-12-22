#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema"}))}}),
  });
  const auto twice = [](const pluss::table::ShelfValue& value) {
    return pluss::table::ShelfValue(value.as_series() * 2.0);
  };
  try {
    std::cout << data.map(twice) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
