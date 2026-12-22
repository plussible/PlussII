#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cond = Shelf(pluss::make_series({true, false}, pluss::ScalarType::Bool));

  // "c1"'s label is explicitly missing: an empty-string placeholder paired with an
  // invalid entry in the companion validity mask, the same idiom used whenever a Note
  // needs an explicit NULL cell (see count.md).
  auto label_valid = pluss::make_series({false, true}, pluss::ScalarType::Bool);
  auto choice = DataFrame({
      {"label", Shelf(pluss::make_note({"", "y"}), label_valid)},
  }, pluss::make_note({"c1", "c2"}));

  auto fallback = DataFrame({
      {"label", pluss::make_note({"def0", "def1"})},
  }, pluss::make_note({"c1", "c2"}));

  auto out = DataFrame::select({cond}, {choice}, fallback);
  std::cout << out; std::cout << "\n";
  return 0;
}
