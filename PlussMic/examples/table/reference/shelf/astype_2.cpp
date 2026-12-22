#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto texts = Shelf(pluss::make_note({"1", "2", "3"}));

  auto out = texts.astype(pluss::codem::ScalarType::Int64);
  std::cout << out << "\n";
  std::cout << out.dtype();
  return 0;
}
