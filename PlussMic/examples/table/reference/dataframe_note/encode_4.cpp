#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"Hi", "Pluss!", "a b/c", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  try {
    auto bad = payloads.nt().encode("base32");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
