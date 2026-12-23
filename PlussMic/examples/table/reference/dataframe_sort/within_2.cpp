#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });
  DataFrame bad;
  try {
    auto out = bad.sort().within({"city"}).by("sales").desc().yield();
  } catch (const pluss::Error& e) {
    std::cout << "within: " << e.message() << "\n";
  }
  return 0;
}
