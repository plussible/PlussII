#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi", "Tamale"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12, 5}))},
  });
  std::vector<std::int64_t> rows{2, 0};
  auto selected = frame.case_study().take(rows)
                       .features({"units"});
  std::cout << selected; std::cout << "\n";
  return 0;
}
