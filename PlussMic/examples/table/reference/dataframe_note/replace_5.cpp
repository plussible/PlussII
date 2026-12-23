#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto notes = DataFrame({
      {"text", Shelf(pluss::make_note(
          {"cat and cat", "Cat there", "no match", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto out1 = bad.nt().replace("cat", "dog");
  } catch (const pluss::Error& e) {
    std::cout << "replace: " << e.message() << "\n";
  }
  return 0;
}
