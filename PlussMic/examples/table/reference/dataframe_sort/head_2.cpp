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
    auto top2 = bad.sort().by("sales").desc().head(2);
  } catch (const pluss::Error& e) {
    std::cout << "head: " << e.message() << "\n";
  }
  return 0;
}
