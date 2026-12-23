#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city",  Shelf(pluss::make_note({"Tema", "Accra", "Accra", "Tema"}))},
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0, 200.0}))},
  });
  DataFrame bad;
  try {
    auto out3 = bad.sort()
                  .by("city")
                  .then({DataFrame::ArrangeSpec{"sales", false, true}})
                  .yield();
  } catch (const pluss::Error& e) {
    std::cout << "then: " << e.message() << "\n";
  }
  return 0;
}
