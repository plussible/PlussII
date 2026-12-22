#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto raw2 = DataFrame({
      {"a", Shelf(pluss::make_series({1, 2}))},
      {"b", Shelf(pluss::make_series({10, 20}))},
  }, Shelf(pluss::make_note({"x", "y"})));
  try {
    auto bad_reference = DataFrame({
        {"a", Shelf(pluss::make_series({0, 0}))},
        {"c", Shelf(pluss::make_series({0, 0}))},
    }, Shelf(pluss::make_note({"x", "y"})));
    auto out = raw2.conform(bad_reference);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
