#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi", "Tamale"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12, 5}))},
  });

  auto busy = frame.case_study().where(frame.features("units") >= 10)
                   .features({"city", "units"});
  std::cout << busy; std::cout << "\n";
  return 0;
}
