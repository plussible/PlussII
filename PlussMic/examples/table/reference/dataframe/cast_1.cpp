#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto raw = DataFrame({
      {"opened_at", Shelf(pluss::make_note({"2024-01-01 08:00:00", "bad-date"}))},
      {"closed_at", Shelf(pluss::make_note({"2024-01-02 09:30:00", "2024-01-03 10:45:00"}))},
      {"city",      Shelf(pluss::make_note({"Accra", "Tema"}))},
  });

  ShelfCastOptions options;
  options.format = "%Y-%m-%d %H:%M:%S";
  options.invalid = ParseInvalid::Null;

  auto temporal = raw.features({"opened_at", "closed_at"}).cast(options).timeline();
  std::cout << temporal; std::cout << "\n";
  return 0;
}
