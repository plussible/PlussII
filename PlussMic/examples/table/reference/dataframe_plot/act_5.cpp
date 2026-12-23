#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = DataFrame({
      {"signal", Shelf(pluss::make_series({1.0, 2.0, 1.5, 2.5}))},
      {"label",  Shelf(pluss::make_note({"a", "b", "c", "d"}))},
  });

  try {
    auto bad = tagged.plot().act("label");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
