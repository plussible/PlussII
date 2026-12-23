#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ts = Shelf(pluss::make_timeline({"2024-01-02T00:20:00Z"}));
  try {
    auto bad = ts.tl().shift(1, "week");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
