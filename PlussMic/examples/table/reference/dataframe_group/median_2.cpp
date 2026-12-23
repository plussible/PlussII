#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"amount", Shelf(pluss::make_series({10.0, 50.0, 30.0, 70.0}))},
      {"units", Shelf(pluss::make_series({2.0, 9.0, 1.0, 3.0}))},
  });

  auto out2 = wide.group().by({"city"}).median({"amount"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
