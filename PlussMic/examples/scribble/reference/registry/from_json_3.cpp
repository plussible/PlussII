#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const auto data = Registry::from_json(R"([{"id": 1, "price": 2.5, "city": "Accra"}])");
  std::cout << data.dtypes() << "\n";
  return 0;
}
