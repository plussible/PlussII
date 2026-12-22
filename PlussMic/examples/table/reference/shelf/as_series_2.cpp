#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola"}));
  try {
    const auto& bad = names.as_series();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
