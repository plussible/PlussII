#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto students = DataFrame({
      {"score", Shelf(pluss::make_series({80.0, 90.0, 70.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::cout << students; std::cout << "\n";
  auto score_squared = students.features({"score"}).map(
      [](const ShelfValue& v) {
        const auto x = v.to_dbl();
        return ShelfValue(Shelf(pluss::make_series({x * x})));
      });
  std::cout << score_squared; std::cout << "\n";

  auto squared = students.update(score_squared);
  std::cout << squared; std::cout << "\n";
  return 0;
}
