#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city",   Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"amount", Shelf(pluss::make_series({320.0, 180.0, 240.0}))},
  });
  DataFrame bad;
  try {
    auto chart = bad.plot().bar("city", "amount");
  } catch (const pluss::Error& e) {
    std::cout << "bar: " << e.message() << "\n";
  }
  return 0;
}
