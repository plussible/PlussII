#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({
      {"name", Stream(pluss::make_note({"a", "b"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  const auto data = flat.labels().set("name");
  std::cout << data << "\n" << data.labels().values() << "\n";
  return 0;
}
