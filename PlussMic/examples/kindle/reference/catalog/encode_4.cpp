#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"q", Stream(pluss::make_note({"b", "a", "b"}))},
  });
  pluss::table::EncodeOptions options;
  options.sort_levels = true;
  std::cout << sales.encode("q", pluss::table::EncodeMode::Ordinal, options) << "\n";
  return 0;
}
