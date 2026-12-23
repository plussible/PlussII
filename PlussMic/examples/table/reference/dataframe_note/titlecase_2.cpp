#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto phrases = DataFrame({
      {"phrase", Shelf(pluss::make_note(
          {"don't stop", "rock 'n' roll", "co-op bank"}))},
  });
  std::cout << phrases; std::cout << "\n";

  auto out2 = phrases.nt().titlecase();
  std::cout << out2; std::cout << "\n";
  return 0;
}
