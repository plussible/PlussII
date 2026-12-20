#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"t", Stream(pluss::make_note({"a", "b"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.observe(0) << "\n";
  return 0;
}
