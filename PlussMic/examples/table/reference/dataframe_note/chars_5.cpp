#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"hello world", "Accra", "ab", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  try {
    auto bad = words.nt().chars(0, std::nullopt, 0);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
