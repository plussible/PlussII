#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto paths = DataFrame({
      {"path", Shelf(pluss::make_note(
          {"a/b/c", "x/y", "solo", "z"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out2 = paths.features({"path"}).nt().split("/", 1);
  std::cout << out2; std::cout << "\n";
  return 0;
}
