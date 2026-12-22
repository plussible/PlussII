#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = Shelf(pluss::make_series({true, false, true}, pluss::ScalarType::Bool))
                  .label().set(Shelf(pluss::make_note({"p", "q", "r"})));
  auto too_short = Shelf(pluss::make_series({true, false}, pluss::ScalarType::Bool));
  try {
    auto bad = left.land(too_short);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
