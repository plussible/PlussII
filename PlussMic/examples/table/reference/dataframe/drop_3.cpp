#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto labeled = DataFrame({
      {"city",   pluss::make_note({"Accra", "Tema", "Kumasi", "Tamale"})},
      {"region", pluss::make_note({"south", "south", "middle", "north"})},
      {"units",  pluss::make_series({10.0, 7.0, 12.0, 5.0})},
      {"price",  pluss::make_series({3.0, 4.0, 2.5, 5.0})},
  }).labels().set(pluss::make_note({"A100", "B200", "B200", "D400"}));
  DataFrame bad;
  try {
    auto out = bad.drop({"region"});
  } catch (const pluss::Error& e) {
    std::cout << "drop: " << e.message() << "\n";
  }
  return 0;
}
