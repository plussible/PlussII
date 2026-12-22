#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Stream(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull(std::string_view("unknown")) << "\n";
  return 0;
}
