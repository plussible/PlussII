#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto paths = DataFrame({
      {"path", Shelf(pluss::make_note(
          {"a/b/c", "x/y", "solo", "z"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << paths; std::cout << "\n";

  auto out1 = paths.features({"path"}).nt().split("/");
  std::cout << out1; std::cout << "\n";
  return 0;
}
