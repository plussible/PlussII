#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto mixed = DataFrame({
      {"path", Shelf(pluss::make_note({"a/b", "x", "1/2/3/4"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
  });
  std::cout << mixed; std::cout << "\n";

  auto via_overload1 = mixed.features({"path"}).nt().split("/");
  std::cout << via_overload1; std::cout << "\n";

  auto via_overload2 = mixed.features({"path"}).nt().split("/", TextOptions{});
  std::cout << via_overload2; std::cout << "\n";
  return 0;
}
