#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ids = DataFrame({
      {"id", Shelf(pluss::make_note({"7", "42", "103", ""}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << ids; std::cout << "\n";

  auto zero_padded = ids.nt().pad(4, TextAlign::Right, '0');
  std::cout << zero_padded; std::cout << "\n";
  return 0;
}
