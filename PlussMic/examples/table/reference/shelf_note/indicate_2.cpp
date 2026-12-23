#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto langs = Shelf(pluss::make_note({"pear, plum", "pear, fig", "just-one-word"}));
  auto out2 = langs.nt().indicate(", ", "know_");
  std::cout << out2; std::cout << "\n";
  return 0;
}
