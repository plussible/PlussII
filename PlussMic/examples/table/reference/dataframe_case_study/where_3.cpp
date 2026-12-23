#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi", "Tamale"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12, 5}))},
  });
  auto none = frame.case_study().where(
      pluss::make_series({false, false, false, false}));
  std::cout << "ncases=" << none.ncases() << "\n";
  return 0;
}
