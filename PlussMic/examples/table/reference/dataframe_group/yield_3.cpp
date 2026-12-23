#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tx = DataFrame(
      {
          {"account", Shelf(pluss::make_note({"A", "B", "A", "B"}))},
          {"amount", Shelf(pluss::make_series({40.0, 30.0, 10.0, 20.0}))},
      },
      Shelf(pluss::make_note({"r3", "r2", "r1", "r0"})));

  auto grouped = tx.group({.sort = true})
                   .by({"account"})
                   .yield();
  std::cout << grouped; std::cout << "\n";
  return 0;
}
