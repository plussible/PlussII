#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city", pluss::make_note({"Accra", "Tema", "Kumasi"})},
      {"region", pluss::make_note({"south", "south", "middle"})},
      {"units", pluss::make_series({10.0, 7.0, 12.0})},
      {"price", pluss::make_series({3.0, 4.0, 2.5})},
  }, pluss::make_note({"s1", "s2", "s3"})).title("sales");

  auto out = sales.query("units >= 10 and region == 'south'");
  std::cout << out; std::cout << "\n";
  return 0;
}
