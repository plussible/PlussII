#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto students = DataFrame({
      {"score", Shelf(pluss::make_series({80.0, 90.0, 70.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto city_length = students.features({"city"}).map(
      [](const ShelfValue& v) {
        const auto s = v.to_str();
        return ShelfValue(Shelf(pluss::make_series({static_cast<std::int64_t>(s.size())})));
      });

  auto with_length = students;
  with_length.set("city") = city_length;
  std::cout << with_length; std::cout << "\n";
  return 0;
}
