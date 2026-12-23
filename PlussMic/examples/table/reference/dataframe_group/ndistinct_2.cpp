#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}))},
      {"product", Shelf(pluss::make_note({"Tea", "Coffee", "Tea", "Tea"}))},
      {"rep", Shelf(pluss::make_note({"Ama", "Ama", "Kojo", "Esi"}))},
  });

  auto out2 = wide.group().by({"city"}).ndistinct({"rep"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
