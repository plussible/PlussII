#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto parts = Shelf(pluss::make_note({"A-100", "B-205", "C", "D-400"}));
  try {
    auto bad = parts.nt().extract("[A-Z]-[0-9]+");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
