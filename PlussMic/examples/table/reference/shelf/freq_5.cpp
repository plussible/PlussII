#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto regions = Shelf(pluss::make_note({"east", "west", "east", "north"}));
  Shelf bad;
  try {
    auto tied = bad.freq();
  } catch (const pluss::Error& e) {
    std::cout << "freq: " << e.message() << "\n";
  }
  return 0;
}
