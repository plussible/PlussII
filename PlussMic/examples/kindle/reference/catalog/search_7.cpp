#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  try {
    std::cout << data.search().labels("zz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "search: " << e.message() << "\n";
  }
  return 0;
}
