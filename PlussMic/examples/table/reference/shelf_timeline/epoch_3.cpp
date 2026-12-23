#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline({
      "1970-01-01T00:00:00Z",
      "2024-01-01T00:00:10Z",
  }));
  try {
    auto bad = events.tl().epoch(TimeUnit::Months);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
