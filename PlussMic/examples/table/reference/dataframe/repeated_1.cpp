#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto roster = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Bola", "Ada", "Chen", "Bola"}))},
  });
  std::cout << roster; std::cout << "\n";
  auto groups = roster.features({"student"}).repeated();
  std::cout << groups; std::cout << "\n";
  return 0;
}
