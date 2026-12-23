#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"a-b", "c-d"}))}, {"other", Stream(pluss::make_note({"e-f", "g-h"}))}});
  try {
    std::cout << data.nt().findall("[0-9]+") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "findall: " << e.message() << "\n";
  }
  return 0;
}
