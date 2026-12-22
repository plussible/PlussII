#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto mixed = Shelf(pluss::make_note({"a/b", "x", "1/2/3/4"}),
      pluss::make_series(std::vector<bool>{true, true, false}));

  auto via_overload1 = mixed.split("/");
  auto via_overload2 = mixed.split("/", TextOptions{});
  std::cout << via_overload1; std::cout << "\n";
  std::cout << via_overload2; std::cout << "\n";
  return 0;
}
