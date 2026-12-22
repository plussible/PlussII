#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"code", Stream(pluss::make_note({"12", "Accra"}))}, {"score", Stream(pluss::make_series({1.5, 2.5}))}}),
  });
  const auto converted = data.astype(pluss::codem::ScalarType::Int32);
  std::cout << converted.catalog(0).dtypes() << "\n";
  std::cout << converted.catalog(0).keys("code").invalid() << "\n";
  return 0;
}
