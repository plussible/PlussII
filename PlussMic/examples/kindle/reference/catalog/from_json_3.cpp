#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const auto data = Catalog::from_json(R"([{"id": 1, "price": 2.5, "city": "Accra"}])");
  std::cout << data.dtypes() << "\n";
  return 0;
}
