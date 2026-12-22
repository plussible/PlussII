#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_note({"Accra", "", "Tema", ""}),
      pluss::make_series(std::vector<bool>{true, false, true, false})
  );
  auto out2 = with_gap.distinct(false);
  std::cout << out2; std::cout << "\n";
  return 0;
}
