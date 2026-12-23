#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto decomposed = Shelf(pluss::make_note({"café"}));
  auto precomposed = Shelf(pluss::make_note({"café"}));
  auto out2 = precomposed.nt().normalize(UnicodeForm::NFD);
  std::cout << (out2 == decomposed);
  return 0;
}
