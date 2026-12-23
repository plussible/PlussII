#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"ID-4521", "REF-99", "bad", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out2 = codes.features({"code"}).nt().extract(
      R"(([A-Z]+)-(\d+))", {"prefix", "number"});
  std::cout << out2; std::cout << "\n";

  auto partial = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"ID-4521", "ID-", "REF99", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out3 = partial.features({"code"}).nt().extract(R"(([A-Z]+)-?(\d+)?)");
  std::cout << out3; std::cout << "\n";
  return 0;
}
