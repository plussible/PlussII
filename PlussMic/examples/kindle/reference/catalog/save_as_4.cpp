#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  try {
    data.save_as("xyz", "catalog_demo.xyz");
  } catch (const pluss::Error& e) {
    std::cout << "save_as: " << e.message() << "\n";
  }
  return 0;
}
