#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"Hi", "Pluss!", "a b/c", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out2 = payloads.nt().encode("hex");
  std::cout << out2; std::cout << "\n";
  return 0;
}
