#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto notes = Shelf(pluss::make_note({"a", "b", "c"}));
  try {
    auto out = notes.window(2, ShelfWindowOp::RollingMean);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
