#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi", "Tamale"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12, 5}))},
  });
  auto empty = frame.case_study().slice(3, 1);
  std::cout << "ncases=" << empty.ncases() << " nfeatures=" << empty.nfeatures() << "\n";
  return 0;
}
