#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}));
  try {
    auto bad = events.describe();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
