#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Accra"}))},
      {"kind", Stream(pluss::make_note({"a", "a", "b", "b", "a"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.group().by({"city", "kind"}).sum("sales") << "\n";
  return 0;
}
