#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi", "Tamale"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12, 5}))},
  });
  try {
    (void)frame.case_study().where(pluss::make_series({true, false}));
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
