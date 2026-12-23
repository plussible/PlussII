#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))
                     .label().set(Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"})));
  Shelf bad;
  try {
    auto chart = bad.plot().auto_plot();
  } catch (const pluss::Error& e) {
    std::cout << "auto_plot: " << e.message() << "\n";
  }
  return 0;
}
