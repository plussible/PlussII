#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tz_self = Shelf(pluss::make_timeline({"2024-01-31T00:00:00Z"}));
  auto tz_other = Shelf(pluss::make_timeline({"2024-02-29T00:00:00Z"})).tl().tz("America/New_York");

  try {
    auto bad = tz_self.tl().span(tz_other, TimeUnit::Months);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
