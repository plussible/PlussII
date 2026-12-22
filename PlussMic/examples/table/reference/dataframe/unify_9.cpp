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
  auto common = customers.unify("id", orders);
  auto dup_customers = DataFrame({
      {"id",   Shelf(pluss::make_series({2.0, 2.0, 3.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });

  try {
    auto bad = dup_customers.unify("id", orders, "id", "common", "_right", "one_to_one");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
