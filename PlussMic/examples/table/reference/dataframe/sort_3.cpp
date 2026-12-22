#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });
  auto out4 = df.sort().by({
      DataFrame::ArrangeSpec{"city", true, true},
      DataFrame::ArrangeSpec{"sales", false, true},
  }).yield();
  std::cout << out4; std::cout << "\n";
  return 0;
}
