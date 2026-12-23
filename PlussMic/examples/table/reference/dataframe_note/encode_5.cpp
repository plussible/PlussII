#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto payloads = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"Hi", "Pluss!", "a b/c", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto out1 = bad.nt().encode();
  } catch (const pluss::Error& e) {
    std::cout << "encode: " << e.message() << "\n";
  }
  return 0;
}
