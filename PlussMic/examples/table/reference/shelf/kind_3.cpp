#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto numeric = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto text = Shelf(pluss::make_note({"a", "b"}));
  auto dates = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}));
  Shelf bad;
  try {
    std::cout << (bad.kind() == ShelfKind::Series) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kind: " << e.message() << "\n";
  }
  return 0;
}
