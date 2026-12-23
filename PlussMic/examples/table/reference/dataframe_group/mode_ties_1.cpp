#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto loans = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"status", Shelf(pluss::make_note({"good", "good", "bad", "good"}))},
  });
  std::cout << loans; std::cout << "\n";

  auto out = loans.group().by({"region"}).mode_ties("status");
  std::cout << out; std::cout << "\n";
  return 0;
}
