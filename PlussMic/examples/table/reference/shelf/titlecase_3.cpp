#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto phrases = Shelf(pluss::make_note(
      {"don't stop", "rock 'n' roll", "co-op bank"}));
  Shelf bad;
  try {
    auto out2 = bad.titlecase();
  } catch (const pluss::Error& e) {
    std::cout << "titlecase: " << e.message() << "\n";
  }
  return 0;
}
