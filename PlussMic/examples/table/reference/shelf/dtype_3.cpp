#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"a", "b"}));
  Shelf bad;
  try {
    std::cout << bad.dtype() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dtype: " << e.message() << "\n";
  }
  return 0;
}
