#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"whole", Shelf(pluss::make_note({"3", "14", "159"}))},
      {"part",  Shelf(pluss::make_note({"1.5", "2.25", "x"}))},
  });
  std::cout << df.cast().series() << "\n";
  return 0;
}
