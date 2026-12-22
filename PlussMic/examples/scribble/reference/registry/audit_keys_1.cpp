#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  const auto audit = people.audit_keys(scores, {"id"}, {"id"});
  std::cout << audit.left_records << " " << audit.right_records << "\n" << audit.left_unique << " " << audit.right_unique << "\n" << audit.left_orphans << " " << audit.right_orphans << "\n";
  return 0;
}
