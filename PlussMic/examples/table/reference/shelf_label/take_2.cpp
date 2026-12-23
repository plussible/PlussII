#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  Shelf bad;
  try {
    auto out = bad.label().take({2, 0, 3});
  } catch (const pluss::Error& e) {
    std::cout << "take: " << e.message() << "\n";
  }
  return 0;
}
