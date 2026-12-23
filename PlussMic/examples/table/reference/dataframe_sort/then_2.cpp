#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });
  auto out3 = df.sort()
                .by("city")
                .then({DataFrame::ArrangeSpec{"sales", false, true}})
                .yield();
  std::cout << out3; std::cout << "\n";
  return 0;
}
