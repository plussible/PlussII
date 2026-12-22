#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"default",  Shelf(pluss::make_note({"yes", "yes", "yes", "no", "yes", "no"}))},
      {"is_adult", Shelf(pluss::make_series(std::vector<bool>{true, true, true, true, false, false}))},
  });
  auto prop = df.features({"default", "is_adult"}).freq({
      .kind = DataFrame::FreqKind::Prop,
  });
  std::cout << prop; std::cout << "\n";
  return 0;
}
