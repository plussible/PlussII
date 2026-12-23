#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"status", Shelf(pluss::make_note({"good", "good", "bad", "good"}))},
      {"segment", Shelf(pluss::make_note({"retail", "retail", "sme", "sme"}))},
  });

  auto out2 = wide.group().by({"region"}).mode({"segment"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
