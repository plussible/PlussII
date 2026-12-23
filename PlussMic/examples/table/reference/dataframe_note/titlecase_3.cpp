#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto places = DataFrame({
      {"name", Shelf(pluss::make_note(
          {"accra central market", "east legon", "north kaneshie"}))},
  });
  DataFrame bad;
  try {
    auto out = bad.nt().titlecase();
  } catch (const pluss::Error& e) {
    std::cout << "titlecase: " << e.message() << "\n";
  }
  return 0;
}
