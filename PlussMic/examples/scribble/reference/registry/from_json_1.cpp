#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const auto data = Registry::from_json(R"([{"id": 1, "city": "Accra"}, {"id": 2, "city": "Tema"}])");
  std::cout << data << "\n";
  return 0;
}
