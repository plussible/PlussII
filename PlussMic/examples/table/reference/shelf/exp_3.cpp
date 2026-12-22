#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto notes = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = notes.exp();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
