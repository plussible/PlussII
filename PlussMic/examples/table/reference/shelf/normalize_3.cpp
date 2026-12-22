#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto accented = Shelf(pluss::make_note({"caf\xC3\xA9"}));  // "café"

  try {
    auto out3 = accented.normalize();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
