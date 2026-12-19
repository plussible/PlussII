#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  try {
    std::cout << data.drop_duplicates(std::vector<std::string_view>{"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "drop_duplicates: " << e.message() << "\n";
  }
  return 0;
}
