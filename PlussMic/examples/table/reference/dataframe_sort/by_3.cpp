#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });
  DataFrame::ArrangeSpec spec{"sales", /*ascending=*/false, /*nulls_last=*/true};
  auto out3 = df.sort().by({spec}).yield();
  std::cout << out3; std::cout << "\n";
  return 0;
}
