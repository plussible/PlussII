#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto notes = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto out = notes.between(1.0, 2.0);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
