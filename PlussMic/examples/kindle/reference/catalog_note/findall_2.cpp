#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"aBc", "Dd1"}))}, {"n", Stream(pluss::make_series({1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().findall("[a-c]", {.regex = true, .case_sensitive = false}) << "\n";
  return 0;
}
