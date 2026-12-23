#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0}))
                    .label().set(Shelf(pluss::make_note({"a", "b", "c"})));
  Shelf bad;
  try {
    auto ranged = bad.label().range();
  } catch (const pluss::Error& e) {
    std::cout << "range: " << e.message() << "\n";
  }
  return 0;
}
