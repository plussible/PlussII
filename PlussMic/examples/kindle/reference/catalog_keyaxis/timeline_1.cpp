#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"id", Stream(pluss::make_series({1.0}))},
      {"when", Stream(pluss::make_note({"2024-01-01"}))},
  });
  const auto dated = data.keys({"when"}).cast().timeline();
  const auto picked = dated.keyaxis().timeline();
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
