#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto notes = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"banana", "a.b.c", "no dots", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto out1 = bad.nt().count(".");
  } catch (const pluss::Error& e) {
    std::cout << "count: " << e.message() << "\n";
  }
  return 0;
}
