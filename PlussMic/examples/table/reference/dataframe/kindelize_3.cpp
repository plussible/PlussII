#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"sales", Shelf(pluss::make_series({100.0, 150.0, 90.0}))},
  }, Shelf(pluss::make_note({"o1", "o2", "o3"})));
  pluss::kindle::KindelizePolicy policy;
  policy.materialize_label = true;
  DataFrame bad;
  try {
    auto catalog_with_label = bad.kindelize(policy);
  } catch (const pluss::Error& e) {
    std::cout << "kindelize: " << e.message() << "\n";
  }
  return 0;
}
