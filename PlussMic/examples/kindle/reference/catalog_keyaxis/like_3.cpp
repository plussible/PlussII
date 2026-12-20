#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"user_id", Stream(pluss::make_series({1.0, 2.0}))},
      {"user_name", Stream(pluss::make_note({"Ama", "Kofi"}))},
      {"Score_raw", Stream(pluss::make_series({7.0, 8.0}))},
  });
  const auto picked = data.keyaxis().like("SCORE", false);
  if (picked.keys().empty()) std::cout << "(no keys)";
  for (const auto& key : picked.keys()) std::cout << key << " ";
  std::cout << "\n";
  return 0;
}
