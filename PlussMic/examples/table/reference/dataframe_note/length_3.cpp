#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto out = bad.nt().length();
  } catch (const pluss::Error& e) {
    std::cout << "length: " << e.message() << "\n";
  }
  return 0;
}
