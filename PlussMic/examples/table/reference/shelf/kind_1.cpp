#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto numeric = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto text = Shelf(pluss::make_note({"a", "b"}));
  auto dates = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}));

  std::cout << (numeric.kind() == ShelfKind::Series) << "\n";
  std::cout << (text.kind() == ShelfKind::Note) << "\n";
  std::cout << (dates.kind() == ShelfKind::Timeline);
  return 0;
}
