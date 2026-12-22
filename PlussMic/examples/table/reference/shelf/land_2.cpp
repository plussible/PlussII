#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = Shelf(pluss::make_series({true, false, true}, pluss::ScalarType::Bool))
                  .label().set(Shelf(pluss::make_note({"p", "q", "r"})));
  auto numeric = Shelf(pluss::make_series({1.0, 0.0, 1.0}));
  try {
    auto bad = left.land(numeric);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
