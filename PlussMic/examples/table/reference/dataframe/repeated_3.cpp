#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto roster = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });
  std::cout << roster.features({"student"}).repeated() << "\n";
  return 0;
}
