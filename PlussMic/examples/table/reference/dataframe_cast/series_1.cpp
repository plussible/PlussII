#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({{"whole", Shelf(pluss::make_note({"3", "14", "159"}))}});
  std::cout << df.cast().series() << "\n";
  return 0;
}
