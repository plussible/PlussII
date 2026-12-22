#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });
  auto orders = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 300.0}))},
  });
  DataFrame bad;
  try {
    auto common = bad.unify("id", orders);
  } catch (const pluss::Error& e) {
    std::cout << "unify: " << e.message() << "\n";
  }
  return 0;
}
