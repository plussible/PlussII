#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  const auto audit = people.audit_keys(scores, {"id"}, {"id"});
  std::cout << audit.left_records << " " << audit.right_records << "\n" << audit.left_unique << " " << audit.right_unique << "\n" << audit.left_orphans << " " << audit.right_orphans << "\n";
  return 0;
}
