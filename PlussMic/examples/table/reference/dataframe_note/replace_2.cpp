#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto notes = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"cat and cat", "Cat there", "no match", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out2 = notes.nt().replace("cat", "dog", {.case_sensitive = false});
  std::cout << out2; std::cout << "\n";
  return 0;
}
