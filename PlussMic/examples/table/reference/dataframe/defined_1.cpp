#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto grades = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen"})},
      {"score",   pluss::make_series({88.0, 79.0, 91.0})},
  });

  auto out = grades.defined();
  std::cout << std::boolalpha << out;
  return 0;
}
