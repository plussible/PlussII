#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto langs = Shelf(pluss::make_note({"pear, plum", "pear, fig", "just-one-word", "mars"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out2 = bad.indicate(", ", "know_");
  } catch (const pluss::Error& e) {
    std::cout << "indicate: " << e.message() << "\n";
  }
  return 0;
}
