#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto text = Shelf(pluss::make_note({"2024-01-01T00:00:00Z", "2024-06-30T12:30:00Z"}));
  Shelf bad;
  try {
    std::cout << bad.cast().timeline();
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
