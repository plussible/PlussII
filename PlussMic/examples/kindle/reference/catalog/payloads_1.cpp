#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  const auto payloads = data.payloads();
  std::cout << std::get<0>(payloads).size() << " series, " << std::get<1>(payloads).size() << " notes\n";
  return 0;
}
