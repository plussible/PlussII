#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto notes = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"banana", "a.b.c", "no dots", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << notes; std::cout << "\n";

  auto out1 = notes.nt().count(".");
  std::cout << out1; std::cout << "\n";

  auto out2 = notes.nt().count(".", {.regex = false});
  std::cout << out2; std::cout << "\n";
  return 0;
}
