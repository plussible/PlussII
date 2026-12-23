#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi", "Tamale"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12, 5}))},
  });
  DataFrame bad;
  try {
    auto busy = bad.case_study().where(frame.features("units") >= 10)
                     .features({"city", "units"});
  } catch (const pluss::Error& e) {
    std::cout << "where: " << e.message() << "\n";
  }
  return 0;
}
