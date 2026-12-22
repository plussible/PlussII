#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto jan = DataFrame({
      {"id",     Shelf(pluss::make_series({1, 2}))},
      {"amount", Shelf(pluss::make_series({100.0, 150.0}))},
  }, Shelf(pluss::make_note({"a", "b"})));
  auto feb = DataFrame({
      {"id",     Shelf(pluss::make_series({3, 4}))},
      {"amount", Shelf(pluss::make_series({200.0, 50.0}))},
      {"bonus",  Shelf(pluss::make_series({10.0, 20.0}))},
  }, Shelf(pluss::make_note({"c", "d"})));
  DataFrame bad;
  try {
    auto out = bad.extend(feb, FrameMatchRule::Common);
  } catch (const pluss::Error& e) {
    std::cout << "extend: " << e.message() << "\n";
  }
  return 0;
}
