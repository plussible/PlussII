#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto phrases = Shelf(pluss::make_note(
      {"don't stop", "rock 'n' roll", "co-op bank"}));
  auto out2 = phrases.titlecase();
  std::cout << out2; std::cout << "\n";
  return 0;
}
