#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"ID-4521", "REF-99", "bad", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << codes; std::cout << "\n";

  auto out1 = codes.features({"code"}).nt().extract(R"(([A-Z]+)-(\d+))");
  std::cout << out1; std::cout << "\n";
  return 0;
}
