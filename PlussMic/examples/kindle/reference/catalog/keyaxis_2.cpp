#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({" Accra ", "tema"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  const auto picked = data.keyaxis().note();
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
