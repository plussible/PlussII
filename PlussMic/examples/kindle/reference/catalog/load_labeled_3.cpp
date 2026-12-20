#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_csv("catalog_demo.csv");
  try {
    std::cout << Catalog::load_labeled("catalog_demo.csv", "height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_labeled: " << e.message() << "\n";
  }
  return 0;
}
