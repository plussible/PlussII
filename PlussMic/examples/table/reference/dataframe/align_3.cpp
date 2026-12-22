#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = DataFrame({
      {"price", Shelf(pluss::make_series({10.0, 20.0, 30.0}))},
      {"grade", Shelf(pluss::make_note({"A", "B", "C"}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3"})));
  try {
    auto out = prices.align(DataFrame::AlignSpec{.features = {"price", "price"}});
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
