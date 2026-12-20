#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 4.0, 5.0, 4.0, 6.0, 9.0}))},
      {"kind", Stream(pluss::make_note({"a", "a", "b", "b", "a", "b"}))},
  });
  data.plot().scatter("x", "y", "kind").save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
