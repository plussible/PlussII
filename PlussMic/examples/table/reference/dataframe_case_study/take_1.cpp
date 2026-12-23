#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi", "Tamale"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12, 5}))},
  });

  auto reordered = frame.case_study().take({3, 0, 2});
  std::cout << reordered; std::cout << "\n";
  return 0;
}
