#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"id", Stream(pluss::make_series({1.0}))},
      {"ns", Stream(pluss::make_note({"1000"}))},
  });
  const auto spans = data.keys({"ns"}).cast().duration();
  const auto picked = spans.keyaxis().duration();
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
