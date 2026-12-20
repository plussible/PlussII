#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"id", Stream(pluss::make_note({"a", "b"}))},
      {"x", Stream(pluss::make_series({1.0, 2.0}))},
      {"y", Stream(pluss::make_series({3.0, 4.0}))},
  });
  try {
    std::cout << data.lengthen({"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lengthen: " << e.message() << "\n";
  }
  return 0;
}
