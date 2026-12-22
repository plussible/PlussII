#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto label = Shelf(pluss::make_note({"Accra"}));
  Shelf bad;
  try {
    std::cout << bad.value().to_str();
  } catch (const pluss::Error& e) {
    std::cout << "value: " << e.message() << "\n";
  }
  return 0;
}
