#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto roster = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Bola", "Ada", "Chen", "Bola"}))},
  });
  auto followers = roster.features({"student"}).duplicated();
  std::cout << followers; std::cout << "\n";
  return 0;
}
