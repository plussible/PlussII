#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto people = DataFrame({
      {"First Name", pluss::make_note({"Laurel", "Bola", "Laurel"})},
      {"Last Name", pluss::make_note({"Ork", "Mensah", "Kirk"})},
      {"Age", pluss::make_series({21.0, 19.0, 23.0})},
  }).title("people");
  DataFrame bad;
  try {
    auto out = bad.query("`First Name` == 'Laurel'");
  } catch (const pluss::Error& e) {
    std::cout << "query: " << e.message() << "\n";
  }
  return 0;
}
