#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto people = DataFrame({
      {"First Name", pluss::make_note({"Laurel", "Bola", "Laurel"})},
      {"Last Name", pluss::make_note({"Ork", "Mensah", "Kirk"})},
      {"Age", pluss::make_series({21.0, 19.0, 23.0})},
  }).title("people");

  auto out = people.query("`First Name` == 'Laurel'");
  std::cout << out; std::cout << "\n";
  return 0;
}
