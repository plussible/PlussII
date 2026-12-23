#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))}},
      Shelf(pluss::make_note({"east", "west", "east", "north", "east", "south"})));
  DataFrame bad;
  try {
    auto full = bad.labels().freq();
  } catch (const pluss::Error& e) {
    std::cout << "freq: " << e.message() << "\n";
  }
  return 0;
}
