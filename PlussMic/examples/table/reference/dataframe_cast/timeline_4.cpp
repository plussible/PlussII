#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({{"day", Shelf(pluss::make_note({"2024-03-14", "not a date"}))}});
  try {
    std::cout << df.cast().timeline() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
