#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"2024-01-01"}));
  try {
    const auto& bad = words.as_timeline();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
