#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto texts = Shelf(pluss::make_note({"1.0", "2.0", "3.0"}));
  Shelf bad;
  try {
    std::cout << bad.cast().series();
  } catch (const pluss::Error& e) {
    std::cout << "series: " << e.message() << "\n";
  }
  return 0;
}
