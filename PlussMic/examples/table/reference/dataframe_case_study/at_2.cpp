#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12}))},
  });
  auto last = frame.case_study().at(-1).features({"city"});
  std::cout << last; std::cout << "\n";
  return 0;
}
