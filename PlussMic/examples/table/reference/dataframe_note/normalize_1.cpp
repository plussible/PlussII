#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto titles = DataFrame({
      {"title", Shelf(pluss::make_note(
          {"Hello World", "ASCII text only", "x"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
  });
  std::cout << titles; std::cout << "\n";

  auto out1 = titles.nt().normalize();
  std::cout << out1; std::cout << "\n";
  return 0;
}
