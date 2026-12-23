#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto traffic = DataFrame({
      {"web",    Shelf(pluss::make_series({120.0, 135.0, 128.0, 160.0, 171.0}))},
      {"mobile", Shelf(pluss::make_series({80.0, 95.0, 110.0, 130.0, 150.0}))},
      {"email",  Shelf(pluss::make_series({40.0, 38.0, 45.0, 41.0, 50.0}))},
  });
  auto attempt = [](auto&& draw) {
    try { draw(); } catch (const pluss::Error& e) { std::cout << e.message() << "\n\n"; }
  };

  attempt([&] { traffic.plot().line({.features = {.all_features = true, .exclude_features = {"mobile"}}}); });
  attempt([&] { traffic.plot().line({.features = {.include_features = {"web"}, .exclude_features = {"email"}}}); });
  attempt([&] { traffic.plot().line({.features = {.include_features = {"wbe"}}}); });
  attempt([&] { traffic.plot().line("web", {.features = {.include_features = {"web", "email"}}}); });

  auto names = DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Kumasi"}))}});
  attempt([&] { names.plot().line(); });
  return 0;
}
