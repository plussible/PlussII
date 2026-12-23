#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi", "Tamale"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12, 5}))},
  });
  auto positional = pluss::make_series({false, true, true, false});
  auto middle = frame.case_study().where(positional);
  std::cout << middle; std::cout << "\n";
  return 0;
}
