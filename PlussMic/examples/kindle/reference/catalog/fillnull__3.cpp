#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema"}))}});
  data.fillnull_("none");
  std::cout << data << "\n";
  return 0;
}
