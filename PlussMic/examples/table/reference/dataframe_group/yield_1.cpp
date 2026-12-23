#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tx = DataFrame(
      {
          {"account", Shelf(pluss::make_note({"B", "A", "B", "A"}))},
          {"amount", Shelf(pluss::make_series({20.0, 10.0, 30.0, 40.0}))},
      },
      Shelf(pluss::make_note({"r0", "r1", "r2", "r3"})));

  auto grouped = tx.group({.sort = true})
                   .by({"account"})
                   .yield();
  std::cout << grouped; std::cout << "\n";
  return 0;
}
