#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data_flat = Catalog({
      {"region", Stream(pluss::make_note({"n", "n", "s", "s"}))},
      {"city", Stream(pluss::make_note({"a", "b", "a", "b"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto data = data_flat.labels().set({"region", "city"});
  try {
    std::cout << data.unstack("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unstack: " << e.message() << "\n";
  }
  return 0;
}
