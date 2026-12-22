#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gaps = Shelf(
      pluss::make_note({"Accra", "", "Tema", ""}),
      pluss::make_series(std::vector<bool>{true, false, true, false})
  );
  auto out2 = with_gaps.ndistinct(false);
  std::cout << out2.to_int();
  return 0;
}
