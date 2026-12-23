#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"ID-4521", "REF-99", "bad", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  try {
    auto no_groups = codes.features({"code"}).nt().extract("[A-Z]+");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }

  try {
    auto bad_names = codes.features({"code"}).nt().extract(
        R"(([A-Z]+)-(\d+))", {"only_one_name"});
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
