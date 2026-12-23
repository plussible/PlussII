#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;


    auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                      .label().set(Shelf(pluss::make_note({"r1", "r2", "r3", "r4"})));
    std::cout << tagged; std::cout << "\n";
  Shelf bad;
  try {
      auto out = bad.label().map([](const ShelfValue& v) {
        return ShelfValue(Shelf(pluss::make_note(std::vector<std::string>{v.to_str() + "!"})));
      });
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
