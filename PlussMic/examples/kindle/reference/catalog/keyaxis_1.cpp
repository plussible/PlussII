#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"user_id", Stream(pluss::make_series({1.0}))},
      {"score", Stream(pluss::make_series({2.0}))},
  });
  const auto picked = data.keyaxis().prefix("user");
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
