#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12}))},
  });
  DataFrame bad;
  try {
    auto first = bad.case_study().at(0);
  } catch (const pluss::Error& e) {
    std::cout << "at: " << e.message() << "\n";
  }
  return 0;
}
