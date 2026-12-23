#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"day", Shelf(pluss::make_note({"2024-03-14", "2024-12-25"}))},
  });
  std::cout << df.cast().timeline() << "\n";
  return 0;
}
