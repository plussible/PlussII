#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"Accra"}))}}),
  });
  std::cout << data.keyaxis().series().catalog(0).nkeys() << "\n";
  return 0;
}
