#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto first = Shelf(pluss::make_series({10.0, 20.0}));
  auto notes = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = first.append(notes);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
