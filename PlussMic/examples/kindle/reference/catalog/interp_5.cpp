#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  try {
    const std::vector<std::string_view> chosen = {"height"};
    std::cout << data.interp(chosen) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
