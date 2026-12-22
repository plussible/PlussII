#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame({
      {"name", Shelf(pluss::make_note({"Ama", "Kofi", "Efua"}))},
      {"age",  Shelf(pluss::make_series({30.0, 0.0, 28.0}), pluss::make_series(std::vector<bool>{true, false, true}))},
  }, Shelf(pluss::make_note({"c1", "c2", "c3"})));
  auto right = DataFrame({
      {"age",   Shelf(pluss::make_series({26.0, 40.0, 22.0}))},
      {"score", Shelf(pluss::make_series({88.0, 91.0, 75.0}))},
  }, Shelf(pluss::make_note({"c2", "c3", "c4"})));
  try {
    auto out = left.combine(right, DataFrame::CombineSpec{.collision_suffix = ""});
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
