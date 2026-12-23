#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto self  = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-31T00:00:00Z"}))}});
  auto other = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-02-29T00:00:00Z"}))}})
                   .tl().tz("America/New_York");

  try {
    auto out = self.tl().span(other, TimeUnit::Months);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
