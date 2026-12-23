#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto titles = DataFrame({
      {"title", Shelf(pluss::make_note(
          {"Hello World", "ASCII text only", "x"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
  });
  DataFrame bad;
  try {
    auto out1 = bad.nt().normalize();
  } catch (const pluss::Error& e) {
    std::cout << "normalize: " << e.message() << "\n";
  }
  return 0;
}
