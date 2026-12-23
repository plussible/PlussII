#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto entries = DataFrame({
      {"entry", Shelf(pluss::make_note(
          {"key=value", "no-equals", "a=b=c", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  try {
    auto bad = entries.features({"entry"}).nt().partition("");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
