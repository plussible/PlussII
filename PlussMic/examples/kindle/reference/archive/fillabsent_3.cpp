#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Ho"}))}, {"tag", Stream(pluss::make_note({"a"}))}}),
  });
  std::cout << data.fillabsent(pluss::mic::FillValue("n/a")) << "\n";
  return 0;
}
