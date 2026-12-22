#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });

  auto out = df.sort().by("sales").yield();
  std::cout << out; std::cout << "\n";
  auto out2 = df.sort(false).by("sales").yield();
  std::cout << out2; std::cout << "\n";
  return 0;
}
